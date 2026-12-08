#ifndef WALLET_H
#define WALLET_H
#include "structures.h"

struct Wallet* createWallet();
void freeWallet(struct Wallet *wallet);

#endif
