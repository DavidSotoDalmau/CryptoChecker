#include "benchmark.h"

#include <Arduino.h>
#include <string.h>
#include <math.h>

#include "timer.h"

namespace BenchmarkData
{
const uint8_t kFixedKey[kFixedKeyLength] = {
    0x00U, 0x01U, 0x02U, 0x03U,
    0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU,
    0x0CU, 0x0DU, 0x0EU, 0x0FU};

const uint8_t kMessageBuffer[128U] = {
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
}  // namespace BenchmarkData

namespace
{
constexpr size_t kMetricWidth = 18U;
constexpr size_t kColumnWidth = 18U;
constexpr size_t kMaxSummaryColumns = 16U;

size_t countUnsignedDigits(unsigned long value)
{
    size_t digits = 1U;
    while (value >= 10UL)
    {
        value /= 10UL;
        ++digits;
    }
    return digits;
}

size_t countFixedLength(double value, int digits, const char* suffix)
{
    size_t length = value < 0.0 ? 1U : 0U;
    double absoluteValue = value < 0.0 ? -value : value;
    length += countUnsignedDigits(static_cast<unsigned long>(absoluteValue));
    if (digits > 0)
    {
        length += 1U + static_cast<size_t>(digits);
    }
    if (suffix != nullptr && suffix[0] != '\0')
    {
        length += 1U + strlen(suffix);
    }
    return length;
}

void printPadded(const char* text, size_t width)
{
    Serial.print(text);
    const size_t length = strlen(text);
    for (size_t i = length; i < width; ++i)
    {
        Serial.print(' ');
    }
}

void printPadding(size_t printedLength, size_t width)
{
    for (size_t i = printedLength; i < width; ++i)
    {
        Serial.print(' ');
    }
}

void printSeparator(size_t columnCount)
{
    for (size_t i = 0; i < kMetricWidth; ++i)
    {
        Serial.print('-');
    }
    for (size_t column = 0; column < columnCount; ++column)
    {
        Serial.print('-');
        for (size_t i = 0; i < kColumnWidth; ++i)
        {
            Serial.print('-');
        }
    }
    Serial.println();
}

void printColumnHeader(
    const BenchmarkSummaryEntry* entries,
    const uint8_t* groupIndices,
    size_t groupCount)
{
    printPadded("Metric", kMetricWidth);
    for (size_t i = 0; i < groupCount; ++i)
    {
        Serial.print('|');
        printPadded(entries[groupIndices[i]].benchmarkCase.summaryColumnLabel, kColumnWidth);
    }
    Serial.println();
}

void printValueRow(
    const char* metricLabel,
    const BenchmarkSummaryEntry* entries,
    const uint8_t* groupIndices,
    size_t groupCount,
    void (*printer)(const BenchmarkSummaryEntry&))
{
    printPadded(metricLabel, kMetricWidth);
    for (size_t i = 0; i < groupCount; ++i)
    {
        Serial.print('|');
        printer(entries[groupIndices[i]]);
    }
    Serial.println();
}

void printSizeBytesCell(size_t value)
{
    Serial.print(static_cast<unsigned long>(value));
    Serial.print(F(" B"));
    printPadding(countUnsignedDigits(static_cast<unsigned long>(value)) + 2U, kColumnWidth);
}

void printMicrosCell(uint32_t value)
{
    Serial.print(static_cast<unsigned long>(value));
    Serial.print(F(" us"));
    printPadding(countUnsignedDigits(static_cast<unsigned long>(value)) + 3U, kColumnWidth);
}

void printDoubleCell(double value, const char* suffix)
{
    Serial.print(value, 3);
    Serial.print(' ');
    Serial.print(suffix);
    printPadding(countFixedLength(value, 3, suffix), kColumnWidth);
}

void printOutputSizeRowCell(const BenchmarkSummaryEntry& entry)
{
    printSizeBytesCell(entry.benchmarkCase.algorithm->outputSize());
}

void printMessageSizeRowCell(const BenchmarkSummaryEntry& entry)
{
    printSizeBytesCell(entry.context.messageLength);
}

void printIterationsRowCell(const BenchmarkSummaryEntry& entry)
{
    const unsigned long value = static_cast<unsigned long>(entry.context.iterations);
    Serial.print(value);
    printPadding(countUnsignedDigits(value), kColumnWidth);
}

void printWarmupRowCell(const BenchmarkSummaryEntry& entry)
{
    const unsigned long value = static_cast<unsigned long>(entry.context.warmupIterations);
    Serial.print(value);
    printPadding(countUnsignedDigits(value), kColumnWidth);
}

void printMinimumRowCell(const BenchmarkSummaryEntry& entry)
{
    printMicrosCell(entry.stats.minimumMicros);
}

void printAverageRowCell(const BenchmarkSummaryEntry& entry)
{
    printMicrosCell(entry.stats.averageMicros);
}

void printMaximumRowCell(const BenchmarkSummaryEntry& entry)
{
    printMicrosCell(entry.stats.maximumMicros);
}

void printStdDeviationRowCell(const BenchmarkSummaryEntry& entry)
{
    printDoubleCell(entry.stats.standardDeviationMicros, "us");
}

void printOperationsPerSecondRowCell(const BenchmarkSummaryEntry& entry)
{
    Serial.print(entry.stats.operationsPerSecond, 3);
    printPadding(countFixedLength(entry.stats.operationsPerSecond, 3, ""), kColumnWidth);
}

void printEstimatedEnergyRowCell(const BenchmarkSummaryEntry& entry)
{
    if (entry.stats.estimatedEnergyMicrojoules >= 1000.0)
    {
        printDoubleCell(entry.stats.estimatedEnergyMicrojoules / 1000.0, "mJ/op");
    }
    else
    {
        printDoubleCell(entry.stats.estimatedEnergyMicrojoules, "uJ/op");
    }
}
}  // namespace

BenchmarkRunner::BenchmarkRunner(
    const MemorySnapshot& memorySnapshot,
    const EnergyProfile& energyProfile)
    : memorySnapshot_(memorySnapshot), energyProfile_(energyProfile)
{
}

BenchmarkStats BenchmarkRunner::run(
    const BenchmarkContext& context,
    CryptoAlgorithm& algorithm) const
{
    uint8_t output[64U] = {0U};
    for (size_t i = 0; i < context.warmupIterations; ++i)
    {
        servicePlatformBackground(i);
        algorithm.compute(
            context.key,
            context.keyLength,
            context.message,
            context.messageLength,
            output);
    }

    uint32_t minimumMicros = UINT32_MAX;
    uint32_t maximumMicros = 0U;
    double mean = 0.0;
    double m2 = 0.0;

    for (size_t i = 0; i < context.iterations; ++i)
    {
        servicePlatformBackground(i);
        const uint32_t start = Timer::nowMicros();
        algorithm.compute(
            context.key,
            context.keyLength,
            context.message,
            context.messageLength,
            output);
        const uint32_t elapsed = Timer::nowMicros() - start;

        minimumMicros = elapsed < minimumMicros ? elapsed : minimumMicros;
        maximumMicros = elapsed > maximumMicros ? elapsed : maximumMicros;

        const double sample = static_cast<double>(elapsed);
        const double delta = sample - mean;
        mean += delta / static_cast<double>(i + 1U);
        const double delta2 = sample - mean;
        m2 += delta * delta2;
    }

    const double variance =
        context.iterations > 1U ? (m2 / static_cast<double>(context.iterations - 1U)) : 0.0;
    BenchmarkStats stats = {};
    stats.minimumMicros = minimumMicros;
    stats.averageMicros = static_cast<uint32_t>(mean + 0.5);
    stats.maximumMicros = maximumMicros;
    stats.averageMicrosExact = mean;
    stats.standardDeviationMicros = sqrt(variance);
    stats.operationsPerSecond = mean > 0.0 ? (1000000.0 / mean) : 0.0;
    stats.estimatedEnergyMicrojoules =
        mean * energyProfile_.activeCurrentAmps * energyProfile_.supplyVoltageVolts;
    return stats;
}

void BenchmarkRunner::printReport(
    const BenchmarkCase& benchmarkCase,
    const BenchmarkContext& context,
    const BenchmarkStats& stats) const
{
    Serial.println(F("================================================="));
    Serial.println();
    Serial.print(F("Algorithm          : "));
    Serial.println(benchmarkCase.algorithm->name());
    Serial.print(F("Implementation     : "));
    Serial.println(benchmarkCase.implementationName);
    if (benchmarkCase.supportsVariableOutput)
    {
        Serial.print(F("Auth output        : "));
        Serial.print(benchmarkCase.configuredOutputBits);
        Serial.println(F(" bits"));
    }
    Serial.println();
    Serial.println(F("================================================="));
    Serial.println();
    Serial.print(F("Output size        : "));
    Serial.print(benchmarkCase.algorithm->outputSize());
    Serial.println(F(" Bytes"));
    Serial.print(F("Message size       : "));
    Serial.print(context.messageLength);
    Serial.println(F(" Bytes"));
    Serial.print(F("Iterations         : "));
    Serial.println(context.iterations);
    Serial.print(F("Warm-up discarded  : "));
    Serial.println(context.warmupIterations);
    Serial.print(F("Minimum            : "));
    Serial.print(stats.minimumMicros);
    Serial.println(F(" us"));
    Serial.print(F("Average            : "));
    Serial.print(stats.averageMicros);
    Serial.println(F(" us"));
    Serial.print(F("Maximum            : "));
    Serial.print(stats.maximumMicros);
    Serial.println(F(" us"));
    Serial.print(F("Std. Deviation     : "));
    Serial.print(stats.standardDeviationMicros, 3);
    Serial.println(F(" us"));
    Serial.print(F("Operations/sec     : "));
    Serial.println(stats.operationsPerSecond, 3);
    Serial.print(F("Estimated energy   : "));
    if (stats.estimatedEnergyMicrojoules >= 1000.0)
    {
        Serial.print(stats.estimatedEnergyMicrojoules / 1000.0, 3);
        Serial.println(F(" mJ/op"));
    }
    else
    {
        Serial.print(stats.estimatedEnergyMicrojoules, 3);
        Serial.println(F(" uJ/op"));
    }
    Serial.println();
}

void BenchmarkRunner::printSummaryReport(
    const BenchmarkSummaryEntry* entries,
    size_t entryCount) const
{
    if (entryCount == 0U)
    {
        return;
    }

    size_t processedMessageSizes = 0U;
    while (processedMessageSizes < entryCount)
    {
        size_t messageLength = 0U;
        bool foundNextMessageLength = false;
        for (size_t i = 0; i < entryCount; ++i)
        {
            bool alreadyProcessed = false;
            for (size_t j = 0; j < i; ++j)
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
                for (size_t j = 0; j < i; ++j)
                {
                    bool duplicate = false;
                    for (size_t k = 0; k < j; ++k)
                    {
                        if (entries[k].context.messageLength == entries[j].context.messageLength)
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

        uint8_t groupIndices[kMaxSummaryColumns] = {0U};
        size_t groupCount = 0U;
        for (size_t i = 0; i < entryCount && groupCount < kMaxSummaryColumns; ++i)
        {
            if (entries[i].context.messageLength == messageLength)
            {
                groupIndices[groupCount++] = static_cast<uint8_t>(i);
            }
        }

        Serial.println(F("================================================="));
        Serial.println(F("Summary table"));
        Serial.print(F("Message size       : "));
        Serial.print(messageLength);
        Serial.println(F(" Bytes"));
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
        Serial.println();
        ++processedMessageSizes;
    }
}
