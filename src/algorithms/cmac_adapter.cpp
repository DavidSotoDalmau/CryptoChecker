#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <tinycrypt/aes.h>
#include <tinycrypt/cmac_mode.h>
}

namespace
{
class Cmac128Adapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "AES-128 CMAC";
    }

    size_t outputSize() const override
    {
        return 16U;
    }

    void compute(
        const uint8_t* key,
        size_t keyLength,
        const uint8_t* message,
        size_t messageLength,
        uint8_t* output) override
    {
        (void)keyLength;
        struct tc_aes_key_sched_struct schedule = {};
        struct tc_cmac_struct state = {};
        tc_cmac_setup(&state, key, &schedule);
        tc_cmac_init(&state);
        tc_cmac_update(&state, message, messageLength);
        tc_cmac_final(output, &state);
    }
};

Cmac128Adapter kInstance;
}  // namespace

CryptoAlgorithm& createCmac128Algorithm()
{
    return kInstance;
}
