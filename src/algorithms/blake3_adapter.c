#include "crypto_algorithm.h"

#include <string.h>

#include <blake3.h>

typedef struct Blake3Algorithm
{
    CryptoAlgorithm base;
} Blake3Algorithm;

static void computeBlake3Keyed(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    uint8_t fullKey[32];
    size_t copyLength = keyLength < sizeof(fullKey) ? keyLength : sizeof(fullKey);
    blake3_hasher hasher;

    memset(fullKey, 0, sizeof(fullKey));
    memcpy(fullKey, key, copyLength);
    blake3_hasher_init_keyed(&hasher, fullKey);
    blake3_hasher_update(&hasher, message, messageLength);
    blake3_hasher_finalize(&hasher, output, algorithm->outputSizeBytes);
}

static const Blake3Algorithm gBlake364 = {{"BLAKE3 (Keyed Mode)", 8U, computeBlake3Keyed}};
static const Blake3Algorithm gBlake396 = {{"BLAKE3 (Keyed Mode)", 12U, computeBlake3Keyed}};
static const Blake3Algorithm gBlake3128 = {{"BLAKE3 (Keyed Mode)", 16U, computeBlake3Keyed}};
static const Blake3Algorithm gBlake3256 = {{"BLAKE3 (Keyed Mode)", 32U, computeBlake3Keyed}};

const CryptoAlgorithm* createBlake3Keyed64Algorithm(void)
{
    return &gBlake364.base;
}

const CryptoAlgorithm* createBlake3Keyed96Algorithm(void)
{
    return &gBlake396.base;
}

const CryptoAlgorithm* createBlake3Keyed128Algorithm(void)
{
    return &gBlake3128.base;
}

const CryptoAlgorithm* createBlake3Keyed256Algorithm(void)
{
    return &gBlake3256.base;
}
