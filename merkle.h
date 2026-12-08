#ifndef MERKLE_H
#define MERKLE_H
#include <stdbool.h>
#include "structures.h"

void createMerkleTree(struct Block *block);
void getMerkleProof(struct MerkleProof *proof, struct Block *block, struct Transaction *transaction);
bool verifyMerkleProof(struct MerkleProof *proof, struct Transaction *transaction, const char *rootHash);
void freeMerkle(struct MerkleNode *node);
void freeProof(struct MerkleProof *proof);

#endif
