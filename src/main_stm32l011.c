#if defined(ARDUINO_ARCH_STM32)

#include <string.h>

#include "benchmark.h"
#include "platform_io.h"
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

typedef struct MinimalBenchmarkRegistration
{
    const CryptoAlgorithm* (*factory)(void);
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
} MinimalBenchmarkRegistration;

static void runBenchmarks(
    BenchmarkRunner* runner,
    const MinimalBenchmarkRegistration* registrations,
    size_t registrationCount)
{
    size_t defaultWarmupIterations = getDefaultBenchmarkWarmupIterations();
    size_t warmupIterations =
        BENCHMARK_FIXED_ITERATIONS < defaultWarmupIterations ?
            BENCHMARK_FIXED_ITERATIONS :
            defaultWarmupIterations;
    size_t i;

    for (i = 0U; i < registrationCount; ++i)
    {
        BenchmarkCase benchmarkCase;
        BenchmarkContext context;
        BenchmarkStats stats;

        benchmarkCase.algorithm = registrations[i].factory();
        benchmarkCase.configuredOutputBits = registrations[i].configuredOutputBits;
        benchmarkCase.implementationName = registrations[i].implementationName;
        benchmarkCase.summaryColumnLabel = registrations[i].summaryColumnLabel;
        benchmarkCase.supportsVariableOutput = registrations[i].supportsVariableOutput;

        memset(&context, 0, sizeof(context));
        context.key = gBenchmarkFixedKey;
        context.keyLength = BENCHMARK_FIXED_KEY_LENGTH;
        context.message = gBenchmarkMessageBuffer;
        context.messageLength = BENCHMARK_FIXED_MESSAGE_SIZE;
        context.iterations = BENCHMARK_FIXED_ITERATIONS;
        context.warmupIterations = warmupIterations;

        stats = benchmarkRunnerRun(runner, &context, benchmarkCase.algorithm);
        benchmarkRunnerPrintReport(runner, &benchmarkCase, &context, &stats);
        platformDelay(25);
    }
}

void setup(void)
{
    MemorySnapshot memorySnapshot;
    EnergyProfile energyProfile;
    BenchmarkRunner runner;
    static const MinimalBenchmarkRegistration registrations[] = {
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

    platformInit(getBenchmarkSerialBaudRate());
    while (!platformSerialReady())
    {
    }

    platformDelay(250);
    platformPrintln();
    platformPrintlnText("Embedded Crypto Benchmark Suite");
    platformPrint("Target: ");
    platformPrintlnText(getBenchmarkTargetName());
    platformPrintlnText("STM32L011 minimal build profile");
    platformPrintln();

    memorySnapshot = captureMemorySnapshot();
    energyProfile.supplyVoltageVolts = BENCHMARK_SUPPLY_VOLTAGE_VOLTS;
    energyProfile.activeCurrentAmps = BENCHMARK_ACTIVE_CURRENT_MA / 1000.0;
    benchmarkRunnerInit(&runner, &memorySnapshot, &energyProfile);

    runBenchmarks(&runner, registrations, sizeof(registrations) / sizeof(registrations[0]));
    platformPrintlnText("Benchmark suite completed.");
}

void loop(void)
{
}

#endif
