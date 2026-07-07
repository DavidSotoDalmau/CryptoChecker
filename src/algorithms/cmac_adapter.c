#include "crypto_algorithm.h"

#include <string.h>

#include <tinycrypt/aes.h>
#include <tinycrypt/cmac_mode.h>

static void computeCmac128(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    struct tc_aes_key_sched_struct schedule;
    struct tc_cmac_struct state;

    (void)algorithm;
    (void)keyLength;
    memset(&schedule, 0, sizeof(schedule));
    memset(&state, 0, sizeof(state));
    tc_cmac_setup(&state, key, &schedule);
    tc_cmac_init(&state);
    tc_cmac_update(&state, message, messageLength);
    tc_cmac_final(output, &state);
}

static const CryptoAlgorithm gCmac128Algorithm = {
    "AES-128 CMAC",
    16U,
    computeCmac128};

const CryptoAlgorithm* createCmac128Algorithm(void)
{
    return &gCmac128Algorithm;
}
