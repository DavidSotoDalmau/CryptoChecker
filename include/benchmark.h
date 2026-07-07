#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stddef.h>
#include <stdint.h>

#include "crypto_algorithm.h"

struct BenchmarkStats
{
    uint32_t minimumMicros;
    uint32_t averageMicros;
    uint32_t maximumMicros;
    double averageMicrosExact;
    double standardDeviationMicros;
    double operationsPerSecond;
    double estimatedEnergyMicrojoules;
};

struct MemorySnapshot
{
    size_t flashUsageBytes;
    size_t ramUsageBytes;
    bool flashUsageAvailable;
    bool ramUsageAvailable;
};

struct EnergyProfile
{
    double supplyVoltageVolts;
    double activeCurrentAmps;
};

struct BenchmarkContext
{
    const uint8_t* key;
    size_t keyLength;
    const uint8_t* message;
    size_t messageLength;
    size_t iterations;
    size_t warmupIterations;
};

struct BenchmarkCase
{
    CryptoAlgorithm* algorithm;
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
};

enum class BenchmarkOutputMode
{
    DetailedAndSummary,
    SummaryOnly
};

struct BenchmarkSummaryEntry
{
    BenchmarkCase benchmarkCase;
    BenchmarkContext context;
    BenchmarkStats stats;
};

class BenchmarkRunner
{
public:
    BenchmarkRunner(
        const MemorySnapshot& memorySnapshot,
        const EnergyProfile& energyProfile);

    BenchmarkStats run(const BenchmarkContext& context, CryptoAlgorithm& algorithm) const;

    void printReport(
        const BenchmarkCase& benchmarkCase,
        const BenchmarkContext& context,
        const BenchmarkStats& stats) const;

    void printSummaryReport(
        const BenchmarkSummaryEntry* entries,
        size_t entryCount) const;

private:
    MemorySnapshot memorySnapshot_;
    EnergyProfile energyProfile_;
};

namespace BenchmarkData
{
constexpr size_t kFixedKeyLength = 16U;
constexpr size_t kDefaultMessageLength = 16U;
constexpr size_t kOutputSizesBits[] = {64U, 96U, 128U, 256U};

extern const uint8_t kFixedKey[kFixedKeyLength];
extern const uint8_t kMessageBuffer[128U];
}  // namespace BenchmarkData

#endif
