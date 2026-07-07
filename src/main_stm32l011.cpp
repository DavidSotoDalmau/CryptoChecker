#if defined(ARDUINO_ARCH_STM32)

#include <Arduino.h>

#include "benchmark.h"
#include "timer.h"

#ifndef BENCHMARK_SUPPLY_VOLTAGE_VOLTS
#define BENCHMARK_SUPPLY_VOLTAGE_VOLTS 3.3
#endif

#ifndef BENCHMARK_ACTIVE_CURRENT_MA
#define BENCHMARK_ACTIVE_CURRENT_MA 80.0
#endif

#ifndef BENCHMARK_FIXED_MESSAGE_SIZE
#define BENCHMARK_FIXED_MESSAGE_SIZE 32U
#endif

#ifndef BENCHMARK_FIXED_ITERATIONS
#define BENCHMARK_FIXED_ITERATIONS 1000U
#endif

#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
CryptoAlgorithm& createSipHash24Algorithm();
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
CryptoAlgorithm& createSipHash128Algorithm();
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
CryptoAlgorithm& createSipHash48_128Algorithm();
#endif

namespace
{
struct MinimalBenchmarkRegistration
{
    CryptoAlgorithm& (*factory)();
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
};

template <size_t N>
void runBenchmarks(
    BenchmarkRunner& runner,
    const MinimalBenchmarkRegistration (&registrations)[N])
{
    const size_t defaultWarmupIterations = getDefaultBenchmarkWarmupIterations();
    const size_t warmupIterations =
        BENCHMARK_FIXED_ITERATIONS < defaultWarmupIterations ?
            BENCHMARK_FIXED_ITERATIONS :
            defaultWarmupIterations;

    for (size_t i = 0; i < N; ++i)
    {
        BenchmarkCase benchmarkCase = {
            &registrations[i].factory(),
            registrations[i].configuredOutputBits,
            registrations[i].implementationName,
            registrations[i].summaryColumnLabel,
            registrations[i].supportsVariableOutput};

        BenchmarkContext context = {};
        context.key = BenchmarkData::kFixedKey;
        context.keyLength = BenchmarkData::kFixedKeyLength;
        context.message = BenchmarkData::kMessageBuffer;
        context.messageLength = BENCHMARK_FIXED_MESSAGE_SIZE;
        context.iterations = BENCHMARK_FIXED_ITERATIONS;
        context.warmupIterations = warmupIterations;

        const BenchmarkStats stats = runner.run(context, *benchmarkCase.algorithm);
        runner.printReport(benchmarkCase, context, stats);
        delay(25);
    }
}
}  // namespace

void setup()
{
    Serial.begin(getBenchmarkSerialBaudRate());
    while (!Serial)
    {
    }

    delay(250);
    Serial.println();
    Serial.println(F("Embedded Crypto Benchmark Suite"));
    Serial.print(F("Target: "));
    Serial.println(getBenchmarkTargetName());
    Serial.println(F("STM32L011 minimal build profile"));
    Serial.println();

    const MemorySnapshot memorySnapshot = captureMemorySnapshot();
    const EnergyProfile energyProfile = {
        BENCHMARK_SUPPLY_VOLTAGE_VOLTS,
        BENCHMARK_ACTIVE_CURRENT_MA / 1000.0};
    BenchmarkRunner runner(memorySnapshot, energyProfile);

    const MinimalBenchmarkRegistration registrations[] = {
#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {createSipHash24Algorithm, 64U, "Audited SipHash-2-4 reference implementation", "SipHash-2-4", false},
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {createSipHash128Algorithm, 128U, "Audited SipHash-128 reference implementation", "SipHash-128", false},
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {createSipHash48_128Algorithm, 128U, "Audited SipHash-4-8-128 reference implementation", "SipHash-4-8-128", false},
#endif
    };

    runBenchmarks(runner, registrations);
    Serial.println(F("Benchmark suite completed."));
}

void loop()
{
}

#endif
