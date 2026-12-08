#include <stdlib.h>
#include <string.h>
#include "hash.h"
#include "sha256.h"

// Returning hash as a char * type 
char* getHash(char *ptr)
{
    char * hash = (char *)calloc(SHA256_HEX_SIZE, sizeof(char));
    sha256_hex(ptr, strlen(ptr), hash);
    return hash; 
}

