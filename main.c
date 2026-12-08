#include <stdio.h>
#include <stdlib.h>
#include "wallet.h"
#include "transaction.h"
#include "utxo.h"
#include "merkle.h"
#include "block.h"
#define BLOCK_SIZE 2
#define NUMBLOCKS 3
#define REWARD 100

int main()
{

    // Declaring blockchain structures
    struct Wallet *alice, *bob, *carol; 
    struct Block *block;
    struct Block *prev = NULL;
    struct UTXO *utxo = NULL;
    struct Transaction *ledgerOne = NULL, *ledgerTwo = NULL, *ledgerThree = NULL;
    
    // Creating blockchain wallets
    printf("\n\n");
    alice = createWallet();
    printf("Alice's public key: ");
    for(int i = 0; i<33; i++)
        printf("%02x", alice->compressedPubkey[i]);
    printf("\n");

    bob = createWallet();
    printf("Bob's public key: ");
    for(int i = 0; i<33; i++)
        printf("%02x", bob->compressedPubkey[i]);
    printf("\n");

    carol = createWallet();
    printf("Carol's public key: ");
    for(int i = 0; i<33; i++)
        printf("%02x", carol->compressedPubkey[i]);
    printf("\n");

    // Creating first block
    printf("\n\n");
    printf("Block 1: \n");
    createCoinbase(alice, REWARD, &ledgerOne, 1, &utxo);
    createTransaction(alice, bob, 33, &ledgerOne, &utxo, 1);
    createTransaction(alice, carol, 33, &ledgerOne, &utxo, 1);
    block = createBlock(&ledgerOne, prev);
    prev = block;
    printf("Current Hash: %.16s | Previous Hash: %.16s | Nonce: %llu\n\n", block->hash, block->prevHash, block->nonce);

    // Creating second block
    printf("Block 2: \n");
    createCoinbase(bob, REWARD, &ledgerTwo, 2, &utxo);
    createTransaction(bob, carol, 33, &ledgerTwo, &utxo, 2);
    createTransaction(carol, alice, 12, &ledgerTwo, &utxo, 2);
    block = createBlock(&ledgerTwo, prev);
    prev = block;
    printf("Current Hash: %.16s | Previous Hash: %.16s | Nonce: %llu\n\n", block->hash, block->prevHash, block->nonce);

    // Creating third block
    printf("Block 3: \n");
    createCoinbase(carol, REWARD, &ledgerThree, 3, &utxo);
    createTransaction(bob, alice, 67, &ledgerThree, &utxo, 3);
    createTransaction(alice, carol, 15, &ledgerThree, &utxo, 3);
    block = createBlock(&ledgerThree, prev);
    prev = block;
    printf("Current Hash: %.16s | Previous Hash: %.16s | Nonce: %llu\n\n", block->hash, block->prevHash, block->nonce);

    // Attempting an overspend
    printf("\n\n");
    int balance = calculateBalance(*bob, utxo); 
    printf("Bob's current balance: %d\n", balance);
    printf("Attempting to overspend\n");
    createTransaction(bob, carol, balance+1, &ledgerThree, &utxo, 3);

    // Signature verification
    printf("\n\n");
    printf("Using Alice's signature to verify her valid transaction to Carol: ");
    printf("%s\n", verifySignature(alice->ctx, alice->compressedPubkey, block->head->next->next) ? "VERIFIED" : "REJECTED");

    printf("Attempting to verify Alice's transaction with Bob's key: ");
    printf("%s\n", verifySignature(bob->ctx, bob->compressedPubkey, block->head->next->next) ? "VERIFIED" : "REJECTED");

    printf("Verifying a signature with an altered transaction hash: ");
    struct Transaction *tx = block->head->next;
    char saved = tx->txid[0];
    tx->txid[0] = (saved == '0') ? '1' : '0';
    printf("%s\n", verifySignature(bob->ctx, bob->compressedPubkey, tx) ? "VERIFIED" : "REJECTED");
    tx->txid[0] = saved;

    printf("Verifying a signature with an altered transaction amount: ");
    int savedAmount = tx->outputs[0].amount;
    tx->outputs[0].amount = 1000; 
    printf("%s\n", verifySignature(bob->ctx, bob->compressedPubkey, tx) ? "VERIFIED" : "REJECTED");
    tx->outputs[0].amount = savedAmount;

    // Merkle Proof Demonstration
    printf("\n\n");
    struct MerkleProof *proof = malloc(sizeof *proof);
    printf("Attempting a Merkle proof for the second transaction in block 3: ");
    getMerkleProof(proof, block, tx);
    printf("%s\n", verifyMerkleProof(proof, tx, block->root->hash) ? "VERIFIED" : "REJECTED");

    printf("Altering the root hash and reattempting a Merkle proof: ");
    char savedHash= block->root->hash[0];
    block->root->hash[0] = (savedHash == '0') ? '1' : '0';
    printf("%s\n", verifyMerkleProof(proof, tx, block->root->hash) ? "VERIFIED" : "REJECTED");
    block->root->hash[0] = savedHash;

    // Chain validation
    printf("\n\n");
    printf("Validating the entire chain as is: ");
    printf("%s\n", validateChain(block) ? "VERIFIED" : "REJECTED");
    printf("Changing a transaction amount in the first block and validating: ");
    struct Transaction *firstBlockTx = block->prev->prev->head->next;
    int savedFirstAmount = firstBlockTx->outputs[0].amount;
    firstBlockTx->outputs[0].amount = 1000;
    printf("%s\n", validateChain(block) ? "VERIFIED" : "REJECTED");
    firstBlockTx->outputs[0].amount = savedFirstAmount;

    printf("Altering the Merkle root of the third block and validating: ");
    char nextSavedHash = block->root->hash[0];
    block->root->hash[0] = (nextSavedHash == '0') ? '1' : '0';
    printf("%s\n", validateChain(block) ? "VERIFIED" : "REJECTED");
    block->root->hash[0] = nextSavedHash;

    printf("Validating the chain after restoring all changes: ");
    printf("%s\n", validateChain(block) ? "VERIFIED" : "REJECTED");

    // Final state of chain
    printf("\n\n");
    printf("Printing all UTXOs:\n");
    traverseUTXO(utxo);
    int totalCoins = NUMBLOCKS*REWARD;
    int utxoSum = sumUTXO(utxo);
    printf("Total coins in the system: %d coins\n", totalCoins);
    printf("Sum of all UTXOs: %d\n", utxoSum);
    if(totalCoins == utxoSum)
        printf("The number of coins rewarded is equal to the sum of the UTXOs, so no coins were created or destroyed by the system\n");
    else
        printf("Mismatch: the sum of the UTXOs does not equal the number of coins rewarded\n");

        // Freeing structures
    struct Block *current = block;
    struct Block *previous;
    while(current != NULL)
    {
        previous = current->prev;
        freeBlock(current);
        current = previous;
    }
    freeUTXO(utxo);
    freeWallet(alice);
    freeWallet(bob);
    freeWallet(carol);
    freeProof(proof);
}

