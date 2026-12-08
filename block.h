#ifndef BLOCK_H
#define BLOCK_H
#include <stdbool.h>
#include "structures.h"

void mineBlock(struct Block *block);
bool verifyMine(struct Block *block);
int traverseBlock(struct Block *block);
struct Block* createBlock(struct Transaction **ledger, struct Block *prev);
void freeBlock(struct Block *block);
bool validateChain(struct Block *last);

#endif
