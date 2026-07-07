#ifndef CRYPTO_ALGORITHM_H
#define CRYPTO_ALGORITHM_H

#include <stddef.h>
#include <stdint.h>

class CryptoAlgorithm
{
public:
    virtual const char* name() const = 0;

    virtual size_t outputSize() const = 0;

    virtual void compute(
        const uint8_t* key,
        size_t keyLength,
        const uint8_t* message,
        size_t messageLength,
        uint8_t* output) = 0;

    virtual ~CryptoAlgorithm() {}
};

#endif
