#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "block.h"
#include "merkle.h"
#include "sha256.h"
#include "transaction.h"
#include "utxo.h"
#include <time.h>
#define DIFFICULTY 2

void mineBlock(struct Block *block)
{
    unsigned long long nonce = 0;
    /* Mining until a nonce is found.
       Note that this can grow incredibly unstable with larger difficulties
    */
    clock_t start = clock();
    int attempts = 0; 
    while(1)
    {
        // Hashing prev, hash, and nonce
        char newHash[1+20+2*SHA256_HEX_SIZE];
        strcpy(newHash, block->prevHash);
        strcat(newHash, block->root->hash);
        char temp[20];
        snprintf(temp, sizeof(temp), "%llu", nonce);
        strcat(newHash, temp);
        sha256_hex(newHash, strlen(newHash), block->hash);
        bool match = true;
        for(int i = 0; i<DIFFICULTY; i++)
        {
            if(block->hash[i] != '0')
            {
                match = false;
                break;
            }
        }
        if(match == true)
        {
            // Recording the time taken to mine
            clock_t end = clock();
            double cpu_time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
            printf("Block successfully mined in %f seconds, after %d attempts\n", cpu_time_used, attempts);
            block->nonce = nonce; 
            break;
        }
        nonce++;
        attempts++;
    }
}

bool verifyMine(struct Block *block)
{
    // Verifying the hash relative to difficulty
    bool match = true;
    for(int i = 0; i<DIFFICULTY; i++)
    {
        if(block->hash[i] != '0')
        {
            match = false;
            break;
        }
    }
    return match; 
}

// Recomputing the Merkle root from the txids without touching the block's stored tree
void computeMerkleRoot(struct Block *block, char out[SHA256_HEX_SIZE])
{
    int size = 0;
    struct Transaction *temp = block->head;
    while(temp != NULL)
    {
        size++;
        temp = temp->next;
    }
    if(size == 0)
    {
        out[0] = '\0';
        return;
    }
    char (*level)[SHA256_HEX_SIZE] = malloc(size * sizeof *level);
    temp = block->head;
    for(int i = 0; i<size; i++)
    {
        strcpy(level[i], temp->txid);
        temp = temp->next;
    }
    while(size > 1)
    {
        int n = (size+1)/2;
        for(int j = 0; j<n; j++)
        {
            char combined[2*SHA256_HEX_SIZE];
            const char *left = level[2*j];
            const char *right;
            if((2*j+1)<size)
            {
                right = level[2*j + 1];
            }else
            {
                right = level[2*j];
            }
            strcpy(combined, left);
            strcat(combined, right);
            // Overwriting level[j] in place is safe: pair j only reads positions 2j and 2j+1
            sha256_hex(combined, strlen(combined), level[j]);
        }
        size = n;
    }
    strcpy(out, level[0]);
    free(level);
}

// Printing each transaction in the block and returning how many there are
int traverseBlock(struct Block *block)
{
    int count = 0; 
    struct Transaction *temp = block->head; 
    while(temp != NULL)
    {
        count++;  
        printf("Transaction #%d | ID: %s\n", count, temp->txid);
        temp = temp->next;
    }
    return count; 
}

struct Block* createBlock(struct Transaction **ledger, struct Block *prev)
{
    // Creating block structure
    struct Block *block = (struct Block*) malloc(sizeof(struct Block));
    block->head = *ledger;
    block->prev = prev; 
    block->next = NULL;
    if(prev != NULL)
    {
        memcpy(block->prevHash, prev->hash, SHA256_HEX_SIZE);
        prev->next = block; 
    }else
    {
        memset(block->prevHash,0,64);
        strcat(block->prevHash, "\0");
    }

    // Mining the block and creating a Merkle tree
    createMerkleTree(block);
    mineBlock(block);
    if(verifyMine(block) == true)
    {
        printf("Block mine verified successfully\n");
    }else
    {
        printf("Incorrect block mine\n");
    }
    return block; 
}

// Freeing the block's transactions, its Merkle tree, and the block itself
void freeBlock(struct Block *block)
{
    struct Transaction *transaction = block->head;
    struct Transaction *nextTransaction;
    while(transaction != NULL)
    {
        nextTransaction = transaction->next;
        free(transaction->txid);
        free(transaction->inputs);
        free(transaction->outputs);
        free(transaction);
        transaction = nextTransaction;
    }
    freeMerkle(block->root);
    free(block->leaves);
    free(block);
}

// Finding the public key on the output an input spends, searching this block and every earlier one
static const unsigned char* findSpentKey(struct Block *block, struct TxInput *input)
{
    struct Block *searchBlock = block;
    while(searchBlock != NULL)
    {
        struct Transaction *searcher = searchBlock->head;
        while(searcher != NULL)
        {
            if(strcmp(searcher->txid, input->prevTxid) == 0)
            {
                if(input->outputIndex < 0 || input->outputIndex >= searcher->outputCount)
                {
                    return NULL;
                }
                return searcher->outputs[input->outputIndex].compressedPubkey;
            }
            searcher = searcher->next;
        }
        searchBlock = searchBlock->prev;
    }
    return NULL;
}

bool validateChain(struct Block *last)
{
    // Validating entire chain from scratch
    secp256k1_context *ctx = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    bool valid = true;
    struct Block *temp = last;
    while(temp != NULL && valid)
    {
        if(temp->prev != NULL)
        {
            if(strcmp(temp->prevHash, temp->prev->hash) != 0)
            {
                valid = false;
                break;
            }
        }else if(temp->prevHash[0] != '\0')
        {
            valid = false;
            break;
        }

        // Each transaction must match its txid and be signed by the owner of the coins it spends
        struct Transaction *tx = temp->head;
        while(tx != NULL && valid)
        {
            char recomputedTxid[SHA256_HEX_SIZE];
            computeTxid(tx, tx->blockNumber, recomputedTxid);
            if(strcmp(recomputedTxid, tx->txid) != 0)
            {
                valid = false;
            }else if(tx->inputCount == 0)
            {
                if(verifySignature(ctx, tx->outputs[0].compressedPubkey, tx) == false)
                {
                    valid = false;
                }
            }else
            {
                for(int i = 0; i<tx->inputCount && valid; i++)
                {
                    const unsigned char *key = findSpentKey(temp, &(tx->inputs[i]));
                    if(key == NULL || verifySignature(ctx, key, tx) == false)
                    {
                        valid = false;
                    }
                }
            }
            tx = tx->next;
        }
        if(valid == false)
        {
            break;
        }

        char root[SHA256_HEX_SIZE];
        computeMerkleRoot(temp, root);
        if(strcmp(root, temp->root->hash) != 0)
        {
            valid = false;
            break;
        }

        char header[1+20+2*SHA256_HEX_SIZE];
        strcpy(header, temp->prevHash);
        strcat(header, temp->root->hash);
        char nonceString[20];
        snprintf(nonceString, sizeof(nonceString), "%llu", temp->nonce);
        strcat(header, nonceString);
        char recomputedHash[SHA256_HEX_SIZE];
        sha256_hex(header, strlen(header), recomputedHash);
        if(strcmp(recomputedHash, temp->hash) != 0)
        {
            valid = false;
            break;
        }

        if(verifyMine(temp) == false)
        {
            valid = false;
            break;
        }
        temp = temp->prev;
    }
    secp256k1_context_destroy(ctx);
    return valid;
}

