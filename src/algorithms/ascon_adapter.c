#include "crypto_algorithm.h"

#include "crypto_auth.h"

static void computeAsconMac(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    (void)algorithm;
    (void)keyLength;
    crypto_auth(output, message, (unsigned long long)messageLength, key);
}

static const CryptoAlgorithm gAsconMacAlgorithm = {
    "Ascon-MAC",
    16U,
    computeAsconMac};

const CryptoAlgorithm* createAsconMacAlgorithm(void)
{
    return &gAsconMacAlgorithm;
}
