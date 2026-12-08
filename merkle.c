#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "merkle.h"
#include "block.h"
#include "hash.h"
#include "sha256.h"

// Building the Merkle tree bottom-up from the txids; an odd node at any level is paired with itself
void createMerkleTree(struct Block *block)
{
    int size = 0;
    struct Transaction *traverser = block->head;
    while(traverser != NULL)
    {
        size++;
        traverser = traverser->next;
    }
    block->leaves = malloc(size*sizeof(struct MerkleNode*)); 
    struct Transaction *temp = block->head;
    for(int i = 0; i<size; i++)
    {
        block->leaves[i] = malloc(sizeof(struct MerkleNode));
        strcpy((block->leaves[i]->hash), temp->txid);
        block->leaves[i]->left = NULL;
        block->leaves[i]->right = NULL; 
        block->leaves[i]->parent = NULL;
        temp = temp->next;
    }
    struct MerkleNode **arr = malloc(size*sizeof(struct MerkleNode*)); 
    for(int tracker = 0; tracker<size; tracker++)
    {
        arr[tracker] = block->leaves[tracker];
    }
    while(size > 1)
    {
        int n = (size+1)/2;
        for(int j = 0; j<n; j++)
        {
            struct MerkleNode *parent = malloc(sizeof(struct MerkleNode));
            parent->parent = NULL; 
            char *concat = (char *)malloc(1000*sizeof(char));
            if((2*j+1)<size)
            {
                parent->left = arr[2*j];
                (parent->left)->parent = parent;
                parent->right = arr[2*j + 1];
                (parent->right)->parent = parent;
            }else
            {
                parent->left = parent->right = arr[2*j];
                (parent->left)->parent = (parent->right)->parent = parent;
            }
            strcpy(concat, parent->left->hash);
            strcat(concat, parent->right->hash);
            char *concatHash = getHash(concat);
            strcpy(parent->hash, concatHash);
            arr[j] = parent;
            free(concatHash);
            free(concat);  
        }
        size = n; 
    }
    block->root = arr[0];
    free(arr);
}

// Collecting the sibling hash at each level from the transaction's leaf up to the root
void getMerkleProof(struct MerkleProof *proof, struct Block *block, struct Transaction *transaction)
{
    int index = 0;
    int size = 0;
    struct Transaction *traverser = block->head;
    while(traverser != NULL)
    {
        size++;
        traverser = traverser->next;
    }
    struct Transaction *temp = block->head; 
    while(temp != NULL)
    {
        if(temp == transaction)
        {
            break; 
        }
        index++;
        temp = temp->next; 
    }
    if(temp == NULL)
    {
        proof->count = 0;
        proof->hashes = NULL;
        proof->position = NULL;
        printf("Transaction not found in given block\n");
        return; 
    }
    int n = size, levels = 0;
    while(n>1)
    {
        levels++; 
        n = (n+1)/2;
    }
    proof->position = (int *)malloc(levels*sizeof(int));
    int i = index;
    proof->hashes = malloc(levels*sizeof(char *));
    struct MerkleNode* tracker = block->leaves[index];
    for(int level = 0; level<levels; level++)
    {
        // position: 1 = sibling is on the right, 0 = sibling is on the left
        struct MerkleNode *sibling;
        if(i%2 == 0)
        {
            sibling = tracker->parent->right;
            proof->position[level] = 1;
        }else
        {
            sibling = tracker->parent->left; 
            proof->position[level] = 0;
        }
        proof->hashes[level] = (char *)malloc(SHA256_HEX_SIZE*sizeof(char));
        strcpy(proof->hashes[level], sibling->hash);
        i = i/2;
        tracker = tracker->parent;
    }
    proof->count = levels; 
}

// Rebuilding the root from the txid and the proof's sibling hashes, then comparing to the expected root
bool verifyMerkleProof(struct MerkleProof *proof, struct Transaction *transaction, const char *rootHash)
{
    char current[SHA256_HEX_SIZE];
    strcpy(current, transaction->txid);
    for(int i = 0; i<proof->count; i++)
    {
        char combined[2 * SHA256_HEX_SIZE];
        if(proof->position[i] == 0)
        {
            strcpy(combined, proof->hashes[i]);
            strcat(combined, current);
        }else
        {
            strcpy(combined, current);
            strcat(combined, proof->hashes[i]);
        }
        sha256_hex(combined, strlen(combined), current);
    }
    return strcmp(current, rootHash)==0;
}

// Freeing children before their parent; a duplicated odd node is only freed once
void freeMerkle(struct MerkleNode *node)
{
    if(node == NULL)
    {
        return;
    }
    freeMerkle(node->left);
    if(node->right != node->left)
    {
        freeMerkle(node->right);
    }
    free(node);
}

void freeProof(struct MerkleProof *proof)
{
    for(int i = 0; i<proof->count; i++)
    {
        free(proof->hashes[i]);
    }
    free(proof->hashes);
    free(proof->position);
    free(proof);
}

