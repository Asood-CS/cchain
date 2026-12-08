#ifndef UTXO_H
#define UTXO_H
#include "structures.h"

void appendUTXO(struct UTXO **utxo, char *txid, int outputIndex, unsigned char compressedPubkey[], int amount);
void removeMarkedNodes(struct UTXO **utxo);
void unMarkUTXO(struct UTXO *utxo);
void traverseUTXO(struct UTXO *utxo);
int calculateBalance(struct Wallet wallet, struct UTXO *utxo);
int sumUTXO(struct UTXO *utxo);
void freeUTXO(struct UTXO *utxo);

#endif
