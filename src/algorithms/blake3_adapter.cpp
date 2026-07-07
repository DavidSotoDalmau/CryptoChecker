#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <blake3.h>
}

namespace
{
class Blake3KeyedAdapter final : public CryptoAlgorithm
{
public:
    explicit Blake3KeyedAdapter(size_t outputBytes) : outputBytes_(outputBytes) {}

    const char* name() const override
    {
        return "BLAKE3 (Keyed Mode)";
    }

    size_t outputSize() const override
    {
        return outputBytes_;
    }

    void compute(
        const uint8_t* key,
        size_t keyLength,
        const uint8_t* message,
        size_t messageLength,
        uint8_t* output) override
    {
        uint8_t fullKey[32U] = {0U};
        const size_t copyLength = keyLength < sizeof(fullKey) ? keyLength : sizeof(fullKey);
        for (size_t i = 0; i < copyLength; ++i)
        {
            fullKey[i] = key[i];
        }

        blake3_hasher hasher;
        blake3_hasher_init_keyed(&hasher, fullKey);
        blake3_hasher_update(&hasher, message, messageLength);
        blake3_hasher_finalize(&hasher, output, outputBytes_);
    }

private:
    size_t outputBytes_;
};

Blake3KeyedAdapter kBlake364(8U);
Blake3KeyedAdapter kBlake396(12U);
Blake3KeyedAdapter kBlake3128(16U);
Blake3KeyedAdapter kBlake3256(32U);
}  // namespace

CryptoAlgorithm& createBlake3Keyed64Algorithm()
{
    return kBlake364;
}

CryptoAlgorithm& createBlake3Keyed96Algorithm()
{
    return kBlake396;
}

CryptoAlgorithm& createBlake3Keyed128Algorithm()
{
    return kBlake3128;
}

CryptoAlgorithm& createBlake3Keyed256Algorithm()
{
    return kBlake3256;
}
