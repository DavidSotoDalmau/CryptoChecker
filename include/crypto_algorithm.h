#ifndef CRYPTO_ALGORITHM_H
#define CRYPTO_ALGORITHM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct CryptoAlgorithm;

typedef void (*CryptoAlgorithmComputeFn)(
    const struct CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output);

typedef struct CryptoAlgorithm
{
    const char* name;
    size_t outputSizeBytes;
    CryptoAlgorithmComputeFn compute;
} CryptoAlgorithm;

const CryptoAlgorithm* createAes128Algorithm(void);
const CryptoAlgorithm* createCmac128Algorithm(void);
const CryptoAlgorithm* createAsconMacAlgorithm(void);
const CryptoAlgorithm* createSipHash24Algorithm(void);
const CryptoAlgorithm* createSipHash128Algorithm(void);
const CryptoAlgorithm* createSipHash48_128Algorithm(void);
const CryptoAlgorithm* createKmac128_64Algorithm(void);
const CryptoAlgorithm* createKmac128_96Algorithm(void);
const CryptoAlgorithm* createKmac128_128Algorithm(void);
const CryptoAlgorithm* createKmac128_256Algorithm(void);
const CryptoAlgorithm* createBlake3Keyed64Algorithm(void);
const CryptoAlgorithm* createBlake3Keyed96Algorithm(void);
const CryptoAlgorithm* createBlake3Keyed128Algorithm(void);
const CryptoAlgorithm* createBlake3Keyed256Algorithm(void);

#endif
