#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wallet.h"
#include "examples_util.h"

// Generating a random secret key and its 33-byte compressed public key
struct Wallet* createWallet()
{
    struct Wallet *wallet = (struct Wallet*)malloc(sizeof(struct Wallet));
    wallet->ctx = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    if (!fill_random(wallet->randomize, sizeof(wallet->randomize))) {
        printf("Failed to generate randomness\n");
        return NULL;
    }
    if (!fill_random(wallet->seckey, sizeof(wallet->seckey))) {
        printf("Failed to generate randomness\n");
        return NULL;
    }
    if (!secp256k1_ec_seckey_verify(wallet->ctx, wallet->seckey)) {
        printf("Generated secret key is invalid. This indicates an issue with the random number generator.\n");
        return NULL;
    }
    secp256k1_ec_pubkey_create(wallet->ctx, &(wallet->pubkey), wallet->seckey);
    size_t len = sizeof(wallet->compressedPubkey);
    secp256k1_ec_pubkey_serialize(wallet->ctx, wallet->compressedPubkey, &len, &(wallet->pubkey), SECP256K1_EC_COMPRESSED);
    return wallet;
}

// Wiping the secret key from memory before freeing the wallet
void freeWallet(struct Wallet *wallet)
{
    secure_erase(wallet->seckey, 32);
    secp256k1_context_destroy(wallet->ctx);
    free(wallet);
}

