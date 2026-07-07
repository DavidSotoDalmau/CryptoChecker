#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "crypto_algorithm.h"

typedef struct BenchmarkStats
{
    uint32_t minimumMicros;
    uint32_t averageMicros;
    uint32_t maximumMicros;
    double averageMicrosExact;
    double standardDeviationMicros;
    double operationsPerSecond;
    double estimatedEnergyMicrojoules;
} BenchmarkStats;

typedef struct MemorySnapshot
{
    size_t flashUsageBytes;
    size_t ramUsageBytes;
    bool flashUsageAvailable;
    bool ramUsageAvailable;
} MemorySnapshot;

typedef struct EnergyProfile
{
    double supplyVoltageVolts;
    double activeCurrentAmps;
} EnergyProfile;

typedef struct BenchmarkContext
{
    const uint8_t* key;
    size_t keyLength;
    const uint8_t* message;
    size_t messageLength;
    size_t iterations;
    size_t warmupIterations;
} BenchmarkContext;

typedef struct BenchmarkCase
{
    const CryptoAlgorithm* algorithm;
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
} BenchmarkCase;

typedef enum BenchmarkOutputMode
{
    DetailedAndSummary,
    SummaryOnly
} BenchmarkOutputMode;

typedef struct BenchmarkSummaryEntry
{
    BenchmarkCase benchmarkCase;
    BenchmarkContext context;
    BenchmarkStats stats;
} BenchmarkSummaryEntry;

typedef struct BenchmarkRunner
{
    MemorySnapshot memorySnapshot;
    EnergyProfile energyProfile;
} BenchmarkRunner;

void benchmarkRunnerInit(
    BenchmarkRunner* runner,
    const MemorySnapshot* memorySnapshot,
    const EnergyProfile* energyProfile);

BenchmarkStats benchmarkRunnerRun(
    const BenchmarkRunner* runner,
    const BenchmarkContext* context,
    const CryptoAlgorithm* algorithm);

void benchmarkRunnerPrintReport(
    const BenchmarkRunner* runner,
    const BenchmarkCase* benchmarkCase,
    const BenchmarkContext* context,
    const BenchmarkStats* stats);

void benchmarkRunnerPrintSummaryReport(
    const BenchmarkRunner* runner,
    const BenchmarkSummaryEntry* entries,
    size_t entryCount);

#define BENCHMARK_FIXED_KEY_LENGTH 16U
#define BENCHMARK_DEFAULT_MESSAGE_LENGTH 16U
#define BENCHMARK_MESSAGE_BUFFER_LENGTH 128U

extern const size_t gBenchmarkOutputSizesBits[4];
extern const uint8_t gBenchmarkFixedKey[BENCHMARK_FIXED_KEY_LENGTH];
extern const uint8_t gBenchmarkMessageBuffer[BENCHMARK_MESSAGE_BUFFER_LENGTH];

#endif
