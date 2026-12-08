#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utxo.h"
#include "examples_util.h"

// Adding a new unspent output to the end of the UTXO list
void appendUTXO(struct UTXO **utxo, char *txid, int outputIndex, unsigned char compressedPubkey[], int amount)
{
    struct UTXO *temp, *r;
    if(*utxo == NULL)
    {
        temp = (struct UTXO *)malloc(sizeof(struct UTXO));
        temp->txid = txid;
        temp->outputIndex = outputIndex;
        memcpy(temp->compressedPubkey, compressedPubkey, 33);
        temp->amount = amount;
        temp->tracker = 0;
        temp->next = NULL;
        *utxo = temp;
    }else
    {
        temp = *utxo; 
        while(temp->next!= NULL)
        {
            temp = temp->next; 
        }
        r = (struct UTXO *)malloc(sizeof(struct UTXO));
        r->txid = txid;
        r->outputIndex = outputIndex;
        memcpy(r->compressedPubkey, compressedPubkey, 33);
        r->amount = amount;
        r->tracker = 0; 
        r->next = NULL; 
        temp->next = r; 
    }

}

// Removing the UTXOs a transaction has spent (marked with tracker == 1)
void removeMarkedNodes(struct UTXO **utxo)
{
    struct UTXO **temp = utxo;
    while(*temp != NULL)
    {
        struct UTXO *node = *temp; 

        if(node->tracker == 1)
        {
            *temp = node->next; 
            free(node);
        }else
        {
            temp = &node->next;
        }
    }
}

// Clearing spend marks so a rejected transaction leaves the UTXO set unchanged
void unMarkUTXO(struct UTXO *utxo)
{
    struct UTXO *temp = utxo;
    while(temp != NULL)
    {
        temp->tracker = 0; 
        temp = temp->next;
    }
}

void traverseUTXO(struct UTXO *utxo)
{
    struct UTXO *temp = utxo; 
    int count = 1; 
    while(temp != NULL)
    {
        printf("Unspent output #%d: ", count);
        printf("%d coins owned by: ", temp->amount);
        print_hex(temp->compressedPubkey, 33);
        temp = temp->next; 
        count++; 
    }
}

// Total of all unspent outputs, i.e. the coin supply currently in circulation
int sumUTXO(struct UTXO *utxo)
{
    struct UTXO *temp = utxo;
    int sum = 0;
    while(temp != NULL)
    {
        sum += temp->amount;
        temp = temp->next;
    }
    return sum;
}

// A wallet's balance is the sum of the UTXOs locked to its public key
int calculateBalance(struct Wallet wallet, struct UTXO *utxo)
{
    int balance = 0;
    struct UTXO *temp = utxo; 
    while(temp != NULL)
    {
        if(memcmp(temp->compressedPubkey, wallet.compressedPubkey, 33) == 0)
        {
            balance += temp->amount;
        }
        temp = temp->next;
    }
    return balance;
}

// Freeing only the nodes; each txid is owned and freed by its transaction
void freeUTXO(struct UTXO *utxo)
{
    struct UTXO *current = utxo;
    struct UTXO *next;
    while(current != NULL)
    {
        next = current->next;
        free(current);
        current = next;
    }
}

