#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <tinycrypt/aes.h>
}

namespace
{
class Aes128Adapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "AES-128";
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
        (void)messageLength;
        (void)keyLength;
        struct tc_aes_key_sched_struct schedule = {};
        tc_aes128_set_encrypt_key(&schedule, key);
        tc_aes_encrypt(output, message, &schedule);
    }
};

Aes128Adapter kInstance;
}  // namespace

CryptoAlgorithm& createAes128Algorithm()
{
    return kInstance;
}
