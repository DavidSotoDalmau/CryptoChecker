#include "crypto_algorithm.h"

#include <string.h>

#include <tinycrypt/aes.h>

static void computeAes128(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    struct tc_aes_key_sched_struct schedule;

    (void)algorithm;
    (void)keyLength;
    (void)messageLength;
    memset(&schedule, 0, sizeof(schedule));
    tc_aes128_set_encrypt_key(&schedule, key);
    tc_aes_encrypt(output, message, &schedule);
}

static const CryptoAlgorithm gAes128Algorithm = {
    "AES-128",
    16U,
    computeAes128};

const CryptoAlgorithm* createAes128Algorithm(void)
{
    return &gAes128Algorithm;
}
