#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include "crypto_auth.h"
}

namespace
{
class AsconMacAdapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "Ascon-MAC";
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
        crypto_auth(output, message, static_cast<unsigned long long>(messageLength), key);
    }
};

AsconMacAdapter kInstance;
}  // namespace

CryptoAlgorithm& createAsconMacAlgorithm()
{
    return kInstance;
}
