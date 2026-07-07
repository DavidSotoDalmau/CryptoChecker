#include "crypto_algorithm.h"

#include <stddef.h>
#include <stdint.h>

extern "C" {
#include <siphash.h>
int siphash48(const void* in, size_t inlen, const void* k, uint8_t* out, size_t outlen);
}

CryptoAlgorithm& createSipHash24Algorithm();
CryptoAlgorithm& createSipHash128Algorithm();
CryptoAlgorithm& createSipHash48_128Algorithm();

namespace
{
#if !defined(BENCHMARK_INCLUDE_SIPHASH24) && !defined(BENCHMARK_INCLUDE_SIPHASH128) && \
    !defined(BENCHMARK_INCLUDE_SIPHASH)
#define BENCHMARK_INCLUDE_SIPHASH24
#define BENCHMARK_INCLUDE_SIPHASH128
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
class SipHash24Adapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "SipHash-2-4";
    }

    size_t outputSize() const override
    {
        return 8U;
    }

    void compute(
        const uint8_t* key,
        size_t keyLength,
        const uint8_t* message,
        size_t messageLength,
        uint8_t* output) override
    {
        (void)keyLength;
        siphash(message, messageLength, key, output, outputSize());
    }
};

SipHash24Adapter kInstance;
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
class SipHash128Adapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "SipHash-128";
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
        siphash(message, messageLength, key, output, outputSize());
    }
};

SipHash128Adapter kSipHash128Instance;
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
class SipHash48_128Adapter final : public CryptoAlgorithm
{
public:
    const char* name() const override
    {
        return "SipHash-4-8-128";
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
        siphash48(message, messageLength, key, output, outputSize());
    }
};

SipHash48_128Adapter kSipHash48_128Instance;
#endif
}  // namespace

CryptoAlgorithm& createSipHash24Algorithm()
{
#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return kInstance;
#else
    return createSipHash128Algorithm();
#endif
}

CryptoAlgorithm& createSipHash128Algorithm()
{
#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return kSipHash128Instance;
#else
    return createSipHash24Algorithm();
#endif
}

CryptoAlgorithm& createSipHash48_128Algorithm()
{
#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return kSipHash48_128Instance;
#else
    return createSipHash128Algorithm();
#endif
}
