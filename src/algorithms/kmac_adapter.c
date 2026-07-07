#include "crypto_algorithm.h"

#include <SP800-185.h>

typedef struct KmacAlgorithm
{
    CryptoAlgorithm base;
} KmacAlgorithm;

static void computeKmac128(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    KMAC128(
        key,
        keyLength * 8U,
        message,
        messageLength * 8U,
        output,
        algorithm->outputSizeBytes * 8U,
        NULL,
        0U);
}

static const KmacAlgorithm gKmac64 = {{"KMAC128", 8U, computeKmac128}};
static const KmacAlgorithm gKmac96 = {{"KMAC128", 12U, computeKmac128}};
static const KmacAlgorithm gKmac128 = {{"KMAC128", 16U, computeKmac128}};
static const KmacAlgorithm gKmac256 = {{"KMAC128", 32U, computeKmac128}};

const CryptoAlgorithm* createKmac128_64Algorithm(void)
{
    return &gKmac64.base;
}

const CryptoAlgorithm* createKmac128_96Algorithm(void)
{
    return &gKmac96.base;
}

const CryptoAlgorithm* createKmac128_128Algorithm(void)
{
    return &gKmac128.base;
}

const CryptoAlgorithm* createKmac128_256Algorithm(void)
{
    return &gKmac256.base;
}
