#include "crypto_algorithm.h"

#include <siphash.h>

int siphash48(const void* in, size_t inlen, const void* k, uint8_t* out, size_t outlen);

#if !defined(BENCHMARK_INCLUDE_SIPHASH24) && !defined(BENCHMARK_INCLUDE_SIPHASH128) && \
    !defined(BENCHMARK_INCLUDE_SIPHASH48_128) && !defined(BENCHMARK_INCLUDE_SIPHASH)
#define BENCHMARK_INCLUDE_SIPHASH24
#define BENCHMARK_INCLUDE_SIPHASH128
#endif

static void computeSipHash24(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    (void)algorithm;
    (void)keyLength;
    siphash(message, messageLength, key, output, 8U);
}

static void computeSipHash128(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    (void)algorithm;
    (void)keyLength;
    siphash(message, messageLength, key, output, 16U);
}

static void computeSipHash48_128(
    const CryptoAlgorithm* algorithm,
    const uint8_t* key,
    size_t keyLength,
    const uint8_t* message,
    size_t messageLength,
    uint8_t* output)
{
    (void)algorithm;
    (void)keyLength;
    siphash48(message, messageLength, key, output, 16U);
}

#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
static const CryptoAlgorithm gSipHash24Algorithm = {
    "SipHash-2-4",
    8U,
    computeSipHash24};
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
static const CryptoAlgorithm gSipHash128Algorithm = {
    "SipHash-128",
    16U,
    computeSipHash128};
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
static const CryptoAlgorithm gSipHash48_128Algorithm = {
    "SipHash-4-8-128",
    16U,
    computeSipHash48_128};
#endif

const CryptoAlgorithm* createSipHash24Algorithm(void)
{
#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return &gSipHash24Algorithm;
#else
    return createSipHash128Algorithm();
#endif
}

const CryptoAlgorithm* createSipHash128Algorithm(void)
{
#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return &gSipHash128Algorithm;
#else
    return createSipHash24Algorithm();
#endif
}

const CryptoAlgorithm* createSipHash48_128Algorithm(void)
{
#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
    return &gSipHash48_128Algorithm;
#else
    return createSipHash128Algorithm();
#endif
}
