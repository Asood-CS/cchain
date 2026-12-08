#ifndef STRUCTURES_H
#define STRUCTURES_H
#include "sha256.h"
#include <assert.h>
#include <secp256k1.h>
struct TxInput
{
    char* prevTxid;
    int outputIndex;
};

struct TxOutput
{
    unsigned char compressedPubkey[33];
    int amount; 
};

struct Transaction
{
    char* txid;
    struct TxInput *inputs;
    int inputCount;
    struct TxOutput *outputs;
    int outputCount;
    struct Transaction * next;
    secp256k1_ecdsa_signature sig;
    int blockNumber;
};

struct UTXO {
    char *txid;
    int outputIndex;
    unsigned char compressedPubkey[33];
    int amount;
    struct UTXO *next;
    int tracker; 
};

struct Wallet
{
    secp256k1_context *ctx;
    unsigned char seckey[32];
    unsigned char randomize[32];
    secp256k1_pubkey pubkey;
    unsigned char compressedPubkey[33];
};

struct MerkleNode
{
    char hash[SHA256_HEX_SIZE];
    struct MerkleNode *parent; 
    struct MerkleNode *left;
    struct MerkleNode *right; 
};

struct MerkleProof
{
    char **hashes;
    int *position;
    int count; 
};

struct Block
{
    char hash[SHA256_HEX_SIZE];
    char prevHash[SHA256_HEX_SIZE];
    unsigned long long nonce;
    struct Block *prev;
    struct Block *next; 
    struct Transaction *head;
    struct MerkleNode *root;
    struct MerkleNode **leaves; 
};
#endif
