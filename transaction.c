#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "transaction.h"
#include "hash.h"
#include "utxo.h"

// Hashing a transaction's inputs, outputs, and block number into a txid, without modifying the transaction
void computeTxid(struct Transaction *transaction, int blockNumber, char out[SHA256_HEX_SIZE])
{
    char *concat = (char *)malloc(1000*sizeof(char));
    concat[0] = '\0'; 
    for(int i = 0; i<transaction->inputCount; i++)
    {
        strcat(concat, transaction->inputs[i].prevTxid);
        char tempIndex[20];
        snprintf(tempIndex, sizeof(tempIndex), "%d", transaction->inputs[i].outputIndex);
        strcat(concat, tempIndex);
    }
    for(int j = 0; j<transaction->outputCount; j++)
    {
        // Public keys are raw bytes, so converting to hex before adding them to the string
        const unsigned char* bytes = (const unsigned char*) transaction->outputs[j].compressedPubkey;
        char pubKeyHex[67];
        pubKeyHex[0] = '\0';
        for(int i = 0; i<33; i++)
        {
            snprintf(pubKeyHex + 2*i, 3, "%02x", bytes[i]);
        }
        strcat(concat, pubKeyHex);
        char tempIndex[20];
        snprintf(tempIndex, sizeof(tempIndex), "%d", transaction->outputs[j].amount);
        strcat(concat, tempIndex);
    }
    char blockId[20];
    snprintf(blockId, sizeof(blockId), "%d", blockNumber);
    strcat(concat, blockId);
    sha256_hex(concat, strlen(concat), out);
    free(concat);
}


// Computing the txid and storing it on the transaction
void createTransactionHash(struct Transaction *transaction, int blockNumber)
{
    transaction->txid = malloc(SHA256_HEX_SIZE);
    char out[SHA256_HEX_SIZE];
    computeTxid(transaction, blockNumber, out);
    strcpy(transaction->txid, out);
}

// Recomputing the txid to catch tampered contents, then checking the signature over the full 32-byte hash
bool verifySignature(secp256k1_context *ctx, const unsigned char compressedPubkey[], struct Transaction *transaction)
{
    unsigned char message[32];
    char recomputed[SHA256_HEX_SIZE];
    computeTxid(transaction, transaction->blockNumber, recomputed);
    if(strcmp(recomputed, transaction->txid) != 0)
    {
        return false;
    }
    sha256_bytes(transaction->txid, strlen(transaction->txid), message);
    secp256k1_pubkey pubkey;
    secp256k1_ec_pubkey_parse(ctx, &pubkey, compressedPubkey, 33);
    return secp256k1_ecdsa_verify(ctx, &(transaction->sig), message, &(pubkey));
}

// Minting the block reward to the miner; always the first transaction in a block
void createCoinbase(struct Wallet *miner, int amount, struct Transaction **ledger, int blockNumber, struct UTXO **utxo)
{
    struct Transaction *transaction = (struct Transaction*) malloc(sizeof(struct Transaction));
    transaction->inputCount = 0;
    transaction->inputs = NULL;
    transaction->outputCount = 1;
    transaction->outputs = malloc(sizeof(struct TxOutput));
    memcpy(transaction->outputs[0].compressedPubkey, miner->compressedPubkey, 33);
    transaction->outputs[0].amount = amount;
    transaction->next = NULL;
    transaction->blockNumber = blockNumber;
    createTransactionHash(transaction, blockNumber);
    appendUTXO(utxo, transaction->txid, 0, transaction->outputs[0].compressedPubkey, transaction->outputs[0].amount);
    unsigned char message[32];
    sha256_bytes(transaction->txid, strlen(transaction->txid), message);
    secp256k1_ecdsa_sign(miner->ctx, &(transaction->sig), message, miner->seckey, NULL, NULL);
    *ledger = transaction;
}

// Selecting the sender's UTXOs, creating outputs (plus change), signing, and updating the UTXO set
bool createTransaction(struct Wallet *sender, struct Wallet *receiver, int amount, struct Transaction **ledger, struct UTXO **utxo, int blockNumber)
{
    if(*ledger == NULL)
    {
        printf("Error: create coinbase before adding transactions\n");
        return false; 
    }
    if(amount <=0)
    {
        printf("Input a positive amount\n");
        return false; 
    }
    struct Transaction *transaction = (struct Transaction*) malloc(sizeof(struct Transaction));
    int tracker = 0;
    struct UTXO *temp = *utxo;
    transaction->blockNumber = blockNumber;
    transaction->inputCount = 0; 
    while(temp != NULL)
    {
        if(tracker>=amount)
        {
            break;
        }
        if(memcmp(temp->compressedPubkey, sender->compressedPubkey, 33) == 0)
        {

            tracker+= temp->amount;
            temp->tracker = 1;
            transaction->inputCount++;  
        }
        temp = temp->next;
    }
    if(tracker < amount)
    {
        printf("Insufficient funds for transaction\n");
        struct UTXO *r = *utxo; 
        while(r != NULL)
        {
            r->tracker = 0; 
            r = r->next; 
        }
        free(transaction);
        return false; 
    }else if(tracker == amount)
    {
        transaction->outputCount = 1;
        transaction->outputs = malloc(sizeof(struct TxOutput));
        transaction->outputs[0].amount = amount;
        memcpy(transaction->outputs[0].compressedPubkey, receiver->compressedPubkey, 33);
    }else
    {
        transaction->outputCount = 2; 
        transaction->outputs = malloc(2*sizeof(struct TxOutput));
        transaction->outputs[0].amount = amount;
        memcpy(transaction->outputs[0].compressedPubkey, receiver->compressedPubkey, 33);
        int remaining = tracker - amount; 
        transaction->outputs[1].amount = remaining;
        memcpy(transaction->outputs[1].compressedPubkey, sender->compressedPubkey, 33);
    }
    struct UTXO *tempTwo = *utxo;
    transaction->inputs = malloc((transaction->inputCount)*sizeof(struct TxInput));
    int count = 0; 
    while(tempTwo != NULL)
    {
        if(tempTwo->tracker == 1)
        {
            transaction->inputs[count].prevTxid = tempTwo->txid;
            transaction->inputs[count].outputIndex = tempTwo->outputIndex;
            count++; 
        }
        tempTwo = tempTwo->next;
    }
    createTransactionHash(transaction, blockNumber);
    unsigned char message[32];
    sha256_bytes(transaction->txid, strlen(transaction->txid), message);
    secp256k1_ecdsa_sign(sender->ctx, &(transaction->sig), message, sender->seckey, NULL, NULL);
    // Verifying against each spent UTXO's key before anything is committed
    struct UTXO *tempThree = *utxo;
    while(tempThree != NULL)
    {
        if(tempThree->tracker == 1)
        {
            if(verifySignature(sender->ctx, tempThree->compressedPubkey, transaction) == false)
            {
                printf("Incorrect signature\n");
                unMarkUTXO(*utxo);
                free(transaction->txid);
                free(transaction->inputs);
                free(transaction->outputs);
                free(transaction);
                return false;
            }
        }
        tempThree = tempThree->next; 
    }
    removeMarkedNodes(utxo);
    transaction->next = NULL;
    for(int j = 0; j<(transaction->outputCount); j++)
    {
        appendUTXO(utxo, transaction->txid, j, transaction->outputs[j].compressedPubkey, transaction->outputs[j].amount);
    }
    struct Transaction **q = ledger; 
    while((*q) -> next != NULL)
    {
        q = &((*q) -> next); 
    }
    (*q) -> next = transaction;
    return true;
}

