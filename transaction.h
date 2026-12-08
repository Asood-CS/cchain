#ifndef TRANSACTION_H
#define TRANSACTION_H
#include <stdbool.h>
#include "structures.h"

void computeTxid(struct Transaction *transaction, int blockNumber, char out[SHA256_HEX_SIZE]);
void createTransactionHash(struct Transaction *transaction, int blockNumber);
bool verifySignature(secp256k1_context *ctx, const unsigned char compressedPubkey[], struct Transaction *transaction);
void createCoinbase(struct Wallet *miner, int amount, struct Transaction **ledger, int blockNumber, struct UTXO **utxo);
bool createTransaction(struct Wallet *sender, struct Wallet *receiver, int amount, struct Transaction **ledger, struct UTXO **utxo, int blockNumber);

#endif
