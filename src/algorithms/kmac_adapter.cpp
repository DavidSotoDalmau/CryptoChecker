#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <SP800-185.h>
}

namespace
{
class Kmac128Adapter final : public CryptoAlgorithm
{
public:
    explicit Kmac128Adapter(size_t outputBytes) : outputBytes_(outputBytes) {}

    const char* name() const override
    {
        return "KMAC128";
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
        KMAC128(
            key,
            keyLength * 8U,
            message,
            messageLength * 8U,
            output,
            outputBytes_ * 8U,
            nullptr,
            0U);
    }

private:
    size_t outputBytes_;
};

Kmac128Adapter kKmac64(8U);
Kmac128Adapter kKmac96(12U);
Kmac128Adapter kKmac128(16U);
Kmac128Adapter kKmac256(32U);
}  // namespace

CryptoAlgorithm& createKmac128_64Algorithm()
{
    return kKmac64;
}

CryptoAlgorithm& createKmac128_96Algorithm()
{
    return kKmac96;
}

CryptoAlgorithm& createKmac128_128Algorithm()
{
    return kKmac128;
}

CryptoAlgorithm& createKmac128_256Algorithm()
{
    return kKmac256;
}
