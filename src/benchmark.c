#include "benchmark.h"

#include <math.h>
#include <string.h>

#include "platform_io.h"
#include "timer.h"

const size_t gBenchmarkOutputSizesBits[4] = {64U, 96U, 128U, 256U};

const uint8_t gBenchmarkFixedKey[BENCHMARK_FIXED_KEY_LENGTH] = {
    0x00U, 0x01U, 0x02U, 0x03U,
    0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU,
    0x0CU, 0x0DU, 0x0EU, 0x0FU};

const uint8_t gBenchmarkMessageBuffer[BENCHMARK_MESSAGE_BUFFER_LENGTH] = {
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U,
    0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U,
    0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU, 0x00U};

enum
{
    kMetricWidth = 18,
    kColumnWidth = 18,
    kMaxSummaryColumns = 16
};

static size_t countUnsignedDigits(unsigned long value)
{
    size_t digits = 1U;
    while (value >= 10UL)
    {
        value /= 10UL;
        ++digits;
    }
    return digits;
}

static size_t countFixedLength(double value, int digits, const char* suffix)
{
    size_t length = value < 0.0 ? 1U : 0U;
    double absoluteValue = value < 0.0 ? -value : value;
    length += countUnsignedDigits((unsigned long)absoluteValue);
    if (digits > 0)
    {
        length += 1U + (size_t)digits;
    }
    if (suffix != NULL && suffix[0] != '\0')
    {
        length += 1U + strlen(suffix);
    }
    return length;
}

static void printPadded(const char* text, size_t width)
{
    size_t length = strlen(text);
    size_t i;

    platformPrint(text);
    for (i = length; i < width; ++i)
    {
        platformPrintChar(' ');
    }
}

static void printPadding(size_t printedLength, size_t width)
{
    size_t i;
    for (i = printedLength; i < width; ++i)
    {
        platformPrintChar(' ');
    }
}

static void printSeparator(size_t columnCount)
{
    size_t i;
    size_t column;

    for (i = 0; i < kMetricWidth; ++i)
    {
        platformPrintChar('-');
    }
    for (column = 0; column < columnCount; ++column)
    {
        platformPrintChar('-');
        for (i = 0; i < kColumnWidth; ++i)
        {
            platformPrintChar('-');
        }
    }
    platformPrintln();
}

static void printColumnHeader(
    const BenchmarkSummaryEntry* entries,
    const uint8_t* groupIndices,
    size_t groupCount)
{
    size_t i;

    printPadded("Metric", kMetricWidth);
    for (i = 0; i < groupCount; ++i)
    {
        platformPrintChar('|');
        printPadded(entries[groupIndices[i]].benchmarkCase.summaryColumnLabel, kColumnWidth);
    }
    platformPrintln();
}

typedef void (*SummaryCellPrinter)(const BenchmarkSummaryEntry* entry);

static void printValueRow(
    const char* metricLabel,
    const BenchmarkSummaryEntry* entries,
    const uint8_t* groupIndices,
    size_t groupCount,
    SummaryCellPrinter printer)
{
    size_t i;

    printPadded(metricLabel, kMetricWidth);
    for (i = 0; i < groupCount; ++i)
    {
        platformPrintChar('|');
        printer(&entries[groupIndices[i]]);
    }
    platformPrintln();
}

static void printSizeBytesCell(size_t value)
{
    platformPrintUnsigned((unsigned long)value);
    platformPrint(" B");
    printPadding(countUnsignedDigits((unsigned long)value) + 2U, kColumnWidth);
}

static void printMicrosCell(uint32_t value)
{
    platformPrintUnsigned((unsigned long)value);
    platformPrint(" us");
    printPadding(countUnsignedDigits((unsigned long)value) + 3U, kColumnWidth);
}

static void printDoubleCell(double value, const char* suffix)
{
    platformPrintDouble(value, 3);
    platformPrintChar(' ');
    platformPrint(suffix);
    printPadding(countFixedLength(value, 3, suffix), kColumnWidth);
}

static void printOutputSizeRowCell(const BenchmarkSummaryEntry* entry)
{
    printSizeBytesCell(entry->benchmarkCase.algorithm->outputSizeBytes);
}

static void printMessageSizeRowCell(const BenchmarkSummaryEntry* entry)
{
    printSizeBytesCell(entry->context.messageLength);
}

static void printIterationsRowCell(const BenchmarkSummaryEntry* entry)
{
    unsigned long value = (unsigned long)entry->context.iterations;
    platformPrintUnsigned(value);
    printPadding(countUnsignedDigits(value), kColumnWidth);
}

static void printWarmupRowCell(const BenchmarkSummaryEntry* entry)
{
    unsigned long value = (unsigned long)entry->context.warmupIterations;
    platformPrintUnsigned(value);
    printPadding(countUnsignedDigits(value), kColumnWidth);
}

static void printMinimumRowCell(const BenchmarkSummaryEntry* entry)
{
    printMicrosCell(entry->stats.minimumMicros);
}

static void printAverageRowCell(const BenchmarkSummaryEntry* entry)
{
    printMicrosCell(entry->stats.averageMicros);
}

static void printMaximumRowCell(const BenchmarkSummaryEntry* entry)
{
    printMicrosCell(entry->stats.maximumMicros);
}

static void printStdDeviationRowCell(const BenchmarkSummaryEntry* entry)
{
    printDoubleCell(entry->stats.standardDeviationMicros, "us");
}

static void printOperationsPerSecondRowCell(const BenchmarkSummaryEntry* entry)
{
    platformPrintDouble(entry->stats.operationsPerSecond, 3);
    printPadding(countFixedLength(entry->stats.operationsPerSecond, 3, ""), kColumnWidth);
}

static void printEstimatedEnergyRowCell(const BenchmarkSummaryEntry* entry)
{
    if (entry->stats.estimatedEnergyMicrojoules >= 1000.0)
    {
        printDoubleCell(entry->stats.estimatedEnergyMicrojoules / 1000.0, "mJ/op");
    }
    else
    {
        printDoubleCell(entry->stats.estimatedEnergyMicrojoules, "uJ/op");
    }
}

void benchmarkRunnerInit(
    BenchmarkRunner* runner,
    const MemorySnapshot* memorySnapshot,
    const EnergyProfile* energyProfile)
{
    runner->memorySnapshot = *memorySnapshot;
    runner->energyProfile = *energyProfile;
}

BenchmarkStats benchmarkRunnerRun(
    const BenchmarkRunner* runner,
    const BenchmarkContext* context,
    const CryptoAlgorithm* algorithm)
{
    uint8_t output[64] = {0U};
    uint32_t minimumMicros = UINT32_MAX;
    uint32_t maximumMicros = 0U;
    double mean = 0.0;
    double m2 = 0.0;
    size_t i;
    double variance;
    BenchmarkStats stats;

    (void)runner;

    for (i = 0U; i < context->warmupIterations; ++i)
    {
        servicePlatformBackground(i);
        algorithm->compute(
            algorithm,
            context->key,
            context->keyLength,
            context->message,
            context->messageLength,
            output);
    }

    for (i = 0U; i < context->iterations; ++i)
    {
        uint32_t start;
        uint32_t elapsed;
        double sample;
        double delta;
        double delta2;

        servicePlatformBackground(i);
        start = benchmarkNowMicros();
        algorithm->compute(
            algorithm,
            context->key,
            context->keyLength,
            context->message,
            context->messageLength,
            output);
        elapsed = benchmarkNowMicros() - start;

        if (elapsed < minimumMicros)
        {
            minimumMicros = elapsed;
        }
        if (elapsed > maximumMicros)
        {
            maximumMicros = elapsed;
        }

        sample = (double)elapsed;
        delta = sample - mean;
        mean += delta / (double)(i + 1U);
        delta2 = sample - mean;
        m2 += delta * delta2;
    }

    variance = context->iterations > 1U ? (m2 / (double)(context->iterations - 1U)) : 0.0;
    memset(&stats, 0, sizeof(stats));
    stats.minimumMicros = minimumMicros;
    stats.averageMicros = (uint32_t)(mean + 0.5);
    stats.maximumMicros = maximumMicros;
    stats.averageMicrosExact = mean;
    stats.standardDeviationMicros = sqrt(variance);
    stats.operationsPerSecond = mean > 0.0 ? (1000000.0 / mean) : 0.0;
    stats.estimatedEnergyMicrojoules =
        mean * runner->energyProfile.activeCurrentAmps * runner->energyProfile.supplyVoltageVolts;
    return stats;
}

void benchmarkRunnerPrintReport(
    const BenchmarkRunner* runner,
    const BenchmarkCase* benchmarkCase,
    const BenchmarkContext* context,
    const BenchmarkStats* stats)
{
    (void)runner;

    platformPrintlnText("=================================================");
    platformPrintln();
    platformPrint("Algorithm          : ");
    platformPrintlnText(benchmarkCase->algorithm->name);
    platformPrint("Implementation     : ");
    platformPrintlnText(benchmarkCase->implementationName);
    if (benchmarkCase->supportsVariableOutput)
    {
        platformPrint("Auth output        : ");
        platformPrintUnsigned((unsigned long)benchmarkCase->configuredOutputBits);
        platformPrintlnText(" bits");
    }
    platformPrintln();
    platformPrintlnText("=================================================");
    platformPrintln();
    platformPrint("Output size        : ");
    platformPrintUnsigned((unsigned long)benchmarkCase->algorithm->outputSizeBytes);
    platformPrintlnText(" Bytes");
    platformPrint("Message size       : ");
    platformPrintUnsigned((unsigned long)context->messageLength);
    platformPrintlnText(" Bytes");
    platformPrint("Iterations         : ");
    platformPrintUnsigned((unsigned long)context->iterations);
    platformPrintln();
    platformPrint("Warm-up discarded  : ");
    platformPrintUnsigned((unsigned long)context->warmupIterations);
    platformPrintln();
    platformPrint("Minimum            : ");
    platformPrintUnsigned((unsigned long)stats->minimumMicros);
    platformPrintlnText(" us");
    platformPrint("Average            : ");
    platformPrintUnsigned((unsigned long)stats->averageMicros);
    platformPrintlnText(" us");
    platformPrint("Maximum            : ");
    platformPrintUnsigned((unsigned long)stats->maximumMicros);
    platformPrintlnText(" us");
    platformPrint("Std. Deviation     : ");
    platformPrintDouble(stats->standardDeviationMicros, 3);
    platformPrintlnText(" us");
    platformPrint("Operations/sec     : ");
    platformPrintDouble(stats->operationsPerSecond, 3);
    platformPrintln();
    platformPrint("Estimated energy   : ");
    if (stats->estimatedEnergyMicrojoules >= 1000.0)
    {
        platformPrintDouble(stats->estimatedEnergyMicrojoules / 1000.0, 3);
        platformPrintlnText(" mJ/op");
    }
    else
    {
        platformPrintDouble(stats->estimatedEnergyMicrojoules, 3);
        platformPrintlnText(" uJ/op");
    }
    platformPrintln();
}

void benchmarkRunnerPrintSummaryReport(
    const BenchmarkRunner* runner,
    const BenchmarkSummaryEntry* entries,
    size_t entryCount)
{
    size_t processedMessageSizes = 0U;

    (void)runner;

    if (entryCount == 0U)
    {
        return;
    }

    while (processedMessageSizes < entryCount)
    {
        size_t messageLength = 0U;
        bool foundNextMessageLength = false;
        uint8_t groupIndices[kMaxSummaryColumns];
        size_t groupCount = 0U;
        size_t i;

        memset(groupIndices, 0, sizeof(groupIndices));

        for (i = 0U; i < entryCount; ++i)
        {
            bool alreadyProcessed = false;
            size_t j;

            for (j = 0U; j < i; ++j)
            {
                if (entries[j].context.messageLength == entries[i].context.messageLength)
                {
                    alreadyProcessed = true;
                    break;
                }
            }

            if (!alreadyProcessed)
            {
                size_t previousUniqueCount = 0U;
                size_t j2;

                for (j2 = 0U; j2 < i; ++j2)
                {
                    bool duplicate = false;
                    size_t k;

                    for (k = 0U; k < j2; ++k)
                    {
                        if (entries[k].context.messageLength == entries[j2].context.messageLength)
                        {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate)
                    {
                        ++previousUniqueCount;
                    }
                }

                if (previousUniqueCount == processedMessageSizes)
                {
                    messageLength = entries[i].context.messageLength;
                    foundNextMessageLength = true;
                    break;
                }
            }
        }

        if (!foundNextMessageLength)
        {
            break;
        }

        for (i = 0U; i < entryCount && groupCount < kMaxSummaryColumns; ++i)
        {
            if (entries[i].context.messageLength == messageLength)
            {
                groupIndices[groupCount++] = (uint8_t)i;
            }
        }

        platformPrintlnText("=================================================");
        platformPrintlnText("Summary table");
        platformPrint("Message size       : ");
        platformPrintUnsigned((unsigned long)messageLength);
        platformPrintlnText(" Bytes");
        printSeparator(groupCount);
        printColumnHeader(entries, groupIndices, groupCount);
        printSeparator(groupCount);
        printValueRow("Output size", entries, groupIndices, groupCount, printOutputSizeRowCell);
        printValueRow("Message size", entries, groupIndices, groupCount, printMessageSizeRowCell);
        printValueRow("Iterations", entries, groupIndices, groupCount, printIterationsRowCell);
        printValueRow("Warm-up discarded", entries, groupIndices, groupCount, printWarmupRowCell);
        printValueRow("Minimum", entries, groupIndices, groupCount, printMinimumRowCell);
        printValueRow("Average", entries, groupIndices, groupCount, printAverageRowCell);
        printValueRow("Maximum", entries, groupIndices, groupCount, printMaximumRowCell);
        printValueRow("Std. Deviation", entries, groupIndices, groupCount, printStdDeviationRowCell);
        printValueRow("Operations/sec", entries, groupIndices, groupCount, printOperationsPerSecondRowCell);
        printValueRow("Estimated energy", entries, groupIndices, groupCount, printEstimatedEnergyRowCell);
        printSeparator(groupCount);
        platformPrintln();
        ++processedMessageSizes;
    }
}
