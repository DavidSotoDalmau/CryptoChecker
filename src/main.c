#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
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

#ifndef BENCHMARK_SELECTION_TIMEOUT_MS
#define BENCHMARK_SELECTION_TIMEOUT_MS 5000UL
#endif

#if !defined(BENCHMARK_INCLUDE_AES) && !defined(BENCHMARK_INCLUDE_CMAC) && \
    !defined(BENCHMARK_INCLUDE_ASCON) && !defined(BENCHMARK_INCLUDE_SIPHASH24) && \
    !defined(BENCHMARK_INCLUDE_SIPHASH48_128) && !defined(BENCHMARK_INCLUDE_SIPHASH128) && \
    !defined(BENCHMARK_INCLUDE_SIPHASH) && !defined(BENCHMARK_INCLUDE_KMAC) && \
    !defined(BENCHMARK_INCLUDE_BLAKE3) && !defined(BENCHMARK_INCLUDE_BLAKE3_128)
#define BENCHMARK_INCLUDE_AES
#define BENCHMARK_INCLUDE_CMAC
#define BENCHMARK_INCLUDE_ASCON
#define BENCHMARK_INCLUDE_SIPHASH24
#define BENCHMARK_INCLUDE_SIPHASH128
#define BENCHMARK_INCLUDE_SIPHASH48_128
#define BENCHMARK_INCLUDE_KMAC
#define BENCHMARK_INCLUDE_BLAKE3
#endif

#if defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_STM32)
#define MAX_SUMMARY_ENTRIES 16U
#else
#define MAX_SUMMARY_ENTRIES 96U
#endif

typedef struct BenchmarkRegistration
{
    const char* selectorId;
    const char* selectorGroup;
    const CryptoAlgorithm* (*factory)(void);
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
} BenchmarkRegistration;

typedef struct SelectorOption
{
    char key;
    const char* token;
    const char* description;
} SelectorOption;

typedef struct OutputModeOption
{
    char key;
    const char* token;
    const char* description;
    BenchmarkOutputMode mode;
} OutputModeOption;

typedef struct MessageSizeOption
{
    char key;
    size_t sizeBytes;
} MessageSizeOption;

typedef struct IterationOption
{
    char key;
    size_t iterations;
} IterationOption;

static BenchmarkSummaryEntry gSummaryEntries[MAX_SUMMARY_ENTRIES];

static void normalizeSelection(char* text)
{
    size_t i;
    for (i = 0U; text[i] != '\0'; ++i)
    {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
}

static bool tokenMatchesRegistration(
    const BenchmarkRegistration* registration,
    const char* token)
{
    return strcmp(token, registration->selectorId) == 0 ||
           strcmp(token, registration->selectorGroup) == 0;
}

static bool optionIsAvailable(
    const BenchmarkRegistration* registrations,
    size_t registrationCount,
    const char* token)
{
    size_t i;
    for (i = 0U; i < registrationCount; ++i)
    {
        if (strcmp(token, registrations[i].selectorId) == 0 ||
            strcmp(token, registrations[i].selectorGroup) == 0)
        {
            return true;
        }
    }
    return false;
}

static bool selectionIncludesRegistration(
    const BenchmarkRegistration* registration,
    const char* selection)
{
    char buffer[96];
    char* token;
    char* context;

    if (selection[0] == '\0' || strcmp(selection, "all") == 0)
    {
        return true;
    }

    memset(buffer, 0, sizeof(buffer));
    strncpy(buffer, selection, sizeof(buffer) - 1U);
    normalizeSelection(buffer);

    context = NULL;
    token = strtok_r(buffer, ", ", &context);
    while (token != NULL)
    {
        if (strcmp(token, "all") == 0 || tokenMatchesRegistration(registration, token))
        {
            return true;
        }
        token = strtok_r(NULL, ", ", &context);
    }
    return false;
}

static size_t countSelectedBenchmarks(
    const BenchmarkRegistration* registrations,
    size_t registrationCount,
    const char* selection)
{
    size_t count = 0U;
    size_t i;

    for (i = 0U; i < registrationCount; ++i)
    {
        if (selectionIncludesRegistration(&registrations[i], selection))
        {
            ++count;
        }
    }
    return count;
}

static void printSelectionMenu(
    const BenchmarkRegistration* registrations,
    size_t registrationCount)
{
    static const SelectorOption options[] = {
        {'a', "all", "run all benchmarks"},
        {'1', "aes", "AES-128"},
        {'2', "cmac", "AES-128 CMAC"},
        {'3', "ascon", "Ascon-MAC"},
        {'4', "siphash24", "SipHash-2-4"},
        {'5', "siphash128", "SipHash-128"},
        {'8', "siphash48_128", "SipHash-4-8-128"},
        {'6', "kmac", "KMAC128 variants"},
        {'7', "blake3", "BLAKE3 keyed variants"}};
    size_t i;

    platformPrintlnText("Selection menu");
    for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        if (!optionIsAvailable(registrations, registrationCount, options[i].token))
        {
            continue;
        }
        platformPrint("  ");
        platformPrintChar(options[i].key);
        platformPrint(" = ");
        platformPrintlnText(options[i].description);
    }
    platformPrintlnText("Text commands: all, aes, cmac, ascon, siphash24, siphash128, siphash48_128, kmac, blake3");
    platformPrintlnText("Subset example: aes,siphash48_128,blake3");
}

static void resolveSelectionFromMenuKey(
    const BenchmarkRegistration* registrations,
    size_t registrationCount,
    char key,
    char* output,
    size_t outputSize)
{
    static const SelectorOption bindings[] = {
        {'a', "all", ""},
        {'1', "aes", ""},
        {'2', "cmac", ""},
        {'3', "ascon", ""},
        {'4', "siphash24", ""},
        {'5', "siphash128", ""},
        {'8', "siphash48_128", ""},
        {'6', "kmac", ""},
        {'7', "blake3", ""}};
    size_t i;

    for (i = 0U; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].key == key &&
            optionIsAvailable(registrations, registrationCount, bindings[i].token))
        {
            strncpy(output, bindings[i].token, outputSize - 1U);
            output[outputSize - 1U] = '\0';
            return;
        }
    }
    output[0] = '\0';
}

static void readSelection(
    const BenchmarkRegistration* registrations,
    size_t registrationCount,
    char* output,
    size_t outputSize)
{
    char buffer[96];
    size_t length = 0U;
    unsigned long start;

    output[0] = '\0';
    memset(buffer, 0, sizeof(buffer));
    printSelectionMenu(registrations, registrationCount);
    platformPrint("Waiting ");
    platformPrintUnsigned(BENCHMARK_SELECTION_TIMEOUT_MS);
    platformPrintlnText(" ms. Default: all");
    platformPrint("> ");

    start = platformMillis();
    while ((platformMillis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        int raw;
        char ch;

        if (platformSerialAvailable() <= 0)
        {
            platformDelay(10);
            continue;
        }

        raw = platformSerialRead();
        if (raw < 0)
        {
            continue;
        }

        ch = (char)raw;
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace((unsigned char)ch) && length == 0U)
        {
            char resolved[32];
            memset(resolved, 0, sizeof(resolved));
            resolveSelectionFromMenuKey(
                registrations,
                registrationCount,
                (char)tolower((unsigned char)ch),
                resolved,
                sizeof(resolved));
            if (resolved[0] != '\0')
            {
                strncpy(output, resolved, outputSize - 1U);
                output[outputSize - 1U] = '\0';
                platformPrintlnText(output);
                return;
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            platformPrintChar(ch);
        }
    }

    if (length == 0U)
    {
        strncpy(output, "all", outputSize - 1U);
        output[outputSize - 1U] = '\0';
        platformPrintlnText("all");
        return;
    }

    normalizeSelection(buffer);
    strncpy(output, buffer, outputSize - 1U);
    output[outputSize - 1U] = '\0';
    platformPrintln();
}

static void runSuite(
    BenchmarkRunner* runner,
    const BenchmarkRegistration* registrations,
    size_t registrationCount,
    const size_t* messageSizes,
    size_t messageSizeCount,
    const char* selection,
    BenchmarkOutputMode outputMode,
    size_t selectedIterations)
{
    size_t summaryEntryCount = 0U;
    size_t caseIndex;

    for (caseIndex = 0U; caseIndex < registrationCount; ++caseIndex)
    {
        BenchmarkCase benchmarkCase;
        size_t sizeIndex;

        if (!selectionIncludesRegistration(&registrations[caseIndex], selection))
        {
            continue;
        }

        benchmarkCase.algorithm = registrations[caseIndex].factory();
        benchmarkCase.configuredOutputBits = registrations[caseIndex].configuredOutputBits;
        benchmarkCase.implementationName = registrations[caseIndex].implementationName;
        benchmarkCase.summaryColumnLabel = registrations[caseIndex].summaryColumnLabel;
        benchmarkCase.supportsVariableOutput = registrations[caseIndex].supportsVariableOutput;

        for (sizeIndex = 0U; sizeIndex < messageSizeCount; ++sizeIndex)
        {
            BenchmarkContext context;
            BenchmarkStats stats;
            size_t defaultWarmupIterations = getDefaultBenchmarkWarmupIterations();

            memset(&context, 0, sizeof(context));
            context.key = gBenchmarkFixedKey;
            context.keyLength = BENCHMARK_FIXED_KEY_LENGTH;
            context.message = gBenchmarkMessageBuffer;
            context.messageLength = messageSizes[sizeIndex];
            context.iterations = selectedIterations;
            context.warmupIterations =
                selectedIterations < defaultWarmupIterations ?
                    selectedIterations :
                    defaultWarmupIterations;

            stats = benchmarkRunnerRun(runner, &context, benchmarkCase.algorithm);
            if (outputMode == DetailedAndSummary)
            {
                benchmarkRunnerPrintReport(runner, &benchmarkCase, &context, &stats);
            }

            if (summaryEntryCount < MAX_SUMMARY_ENTRIES)
            {
                gSummaryEntries[summaryEntryCount].benchmarkCase = benchmarkCase;
                gSummaryEntries[summaryEntryCount].context = context;
                gSummaryEntries[summaryEntryCount].stats = stats;
                ++summaryEntryCount;
            }
            platformDelay(25);
        }
    }

    benchmarkRunnerPrintSummaryReport(runner, gSummaryEntries, summaryEntryCount);
}

static void printOutputModeMenu(void)
{
    static const OutputModeOption options[] = {
        {'d', "detail", "one block per algorithm and size, plus summary", DetailedAndSummary},
        {'s', "summary", "summary tables only", SummaryOnly}};
    size_t i;

    platformPrintlnText("Output mode");
    for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        platformPrint("  ");
        platformPrintChar(options[i].key);
        platformPrint(" = ");
        platformPrintlnText(options[i].description);
    }
    platformPrintlnText("Text commands: detail, summary");
}

static void readOutputMode(BenchmarkOutputMode* outputMode)
{
    static const OutputModeOption options[] = {
        {'d', "detail", "one block per algorithm and size, plus summary", DetailedAndSummary},
        {'s', "summary", "summary tables only", SummaryOnly}};
    char buffer[32];
    size_t length = 0U;
    unsigned long start;

    *outputMode = DetailedAndSummary;
    memset(buffer, 0, sizeof(buffer));
    printOutputModeMenu();
    platformPrint("Waiting ");
    platformPrintUnsigned(BENCHMARK_SELECTION_TIMEOUT_MS);
    platformPrintlnText(" ms. Default: detail");
    platformPrint("> ");

    start = platformMillis();
    while ((platformMillis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        int raw;
        char ch;

        if (platformSerialAvailable() <= 0)
        {
            platformDelay(10);
            continue;
        }

        raw = platformSerialRead();
        if (raw < 0)
        {
            continue;
        }

        ch = (char)raw;
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace((unsigned char)ch) && length == 0U)
        {
            char normalized = (char)tolower((unsigned char)ch);
            size_t i;
            for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
            {
                if (options[i].key == normalized)
                {
                    *outputMode = options[i].mode;
                    platformPrintlnText(options[i].token);
                    return;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = (char)tolower((unsigned char)ch);
            buffer[length] = '\0';
            platformPrintChar(ch);
        }
    }

    if (length == 0U)
    {
        platformPrintlnText("detail");
        return;
    }

    platformPrintln();
    {
        size_t i;
        for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
        {
            if (strcmp(buffer, options[i].token) == 0)
            {
                *outputMode = options[i].mode;
                return;
            }
        }
    }
}

static bool messageSizeIsAvailable(
    const size_t* messageSizes,
    size_t messageSizeCount,
    size_t candidateSize)
{
    size_t i;
    for (i = 0U; i < messageSizeCount; ++i)
    {
        if (messageSizes[i] == candidateSize)
        {
            return true;
        }
    }
    return false;
}

static void printMessageSizeMenu(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    static const MessageSizeOption options[] = {
        {'1', 32U},
        {'2', 64U},
        {'3', 128U}};
    size_t i;

    platformPrintlnText("Message size");
    for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        if (!messageSizeIsAvailable(messageSizes, messageSizeCount, options[i].sizeBytes))
        {
            continue;
        }
        platformPrint("  ");
        platformPrintChar(options[i].key);
        platformPrint(" = ");
        platformPrintUnsigned((unsigned long)options[i].sizeBytes);
        platformPrintlnText(" bytes");
    }
    platformPrintlnText("Text commands: 32, 64, 128");
}

static size_t getDefaultSelectableMessageSize(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    if (messageSizeIsAvailable(messageSizes, messageSizeCount, 32U))
    {
        return 32U;
    }
    return messageSizeCount > 0U ? messageSizes[0] : 32U;
}

static size_t readMessageSizeSelection(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    static const MessageSizeOption options[] = {
        {'1', 32U},
        {'2', 64U},
        {'3', 128U}};
    char buffer[16];
    size_t length = 0U;
    size_t defaultSize = getDefaultSelectableMessageSize(messageSizes, messageSizeCount);
    unsigned long start;

    memset(buffer, 0, sizeof(buffer));
    printMessageSizeMenu(messageSizes, messageSizeCount);
    platformPrint("Waiting ");
    platformPrintUnsigned(BENCHMARK_SELECTION_TIMEOUT_MS);
    platformPrint(" ms. Default: ");
    platformPrintUnsigned((unsigned long)defaultSize);
    platformPrintlnText(" bytes");
    platformPrint("> ");

    start = platformMillis();
    while ((platformMillis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        int raw;
        char ch;
        size_t i;

        if (platformSerialAvailable() <= 0)
        {
            platformDelay(10);
            continue;
        }

        raw = platformSerialRead();
        if (raw < 0)
        {
            continue;
        }

        ch = (char)raw;
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace((unsigned char)ch) && length == 0U)
        {
            for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
            {
                if (options[i].key == ch &&
                    messageSizeIsAvailable(messageSizes, messageSizeCount, options[i].sizeBytes))
                {
                    platformPrintUnsigned((unsigned long)options[i].sizeBytes);
                    platformPrintlnText(" bytes");
                    return options[i].sizeBytes;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            platformPrintChar(ch);
        }
    }

    if (length == 0U)
    {
        platformPrintUnsigned((unsigned long)defaultSize);
        platformPrintlnText(" bytes");
        return defaultSize;
    }

    platformPrintln();
    {
        size_t selectedSize = (size_t)atoi(buffer);
        if (messageSizeIsAvailable(messageSizes, messageSizeCount, selectedSize))
        {
            return selectedSize;
        }
    }
    return defaultSize;
}

static void printIterationMenu(void)
{
    static const IterationOption options[] = {
        {'1', 100U},
        {'2', 1000U},
        {'3', 10000U}};
    size_t i;

    platformPrintlnText("Iterations");
    for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        platformPrint("  ");
        platformPrintChar(options[i].key);
        platformPrint(" = ");
        platformPrintUnsigned((unsigned long)options[i].iterations);
        platformPrintln();
    }
    platformPrintlnText("Text command: any positive integer");
}

static size_t readIterationSelection(void)
{
    static const IterationOption options[] = {
        {'1', 100U},
        {'2', 1000U},
        {'3', 10000U}};
    char buffer[16];
    size_t length = 0U;
    size_t defaultIterations = getDefaultBenchmarkIterations();
    unsigned long start;

    memset(buffer, 0, sizeof(buffer));
    printIterationMenu();
    platformPrint("Waiting ");
    platformPrintUnsigned(BENCHMARK_SELECTION_TIMEOUT_MS);
    platformPrint(" ms. Default: ");
    platformPrintUnsigned((unsigned long)defaultIterations);
    platformPrintln();
    platformPrint("> ");

    start = platformMillis();
    while ((platformMillis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        int raw;
        char ch;
        size_t i;

        if (platformSerialAvailable() <= 0)
        {
            platformDelay(10);
            continue;
        }

        raw = platformSerialRead();
        if (raw < 0)
        {
            continue;
        }

        ch = (char)raw;
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace((unsigned char)ch) && length == 0U)
        {
            for (i = 0U; i < sizeof(options) / sizeof(options[0]); ++i)
            {
                if (options[i].key == ch)
                {
                    platformPrintUnsigned((unsigned long)options[i].iterations);
                    platformPrintln();
                    return options[i].iterations;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            platformPrintChar(ch);
        }
    }

    if (length == 0U)
    {
        platformPrintUnsigned((unsigned long)defaultIterations);
        platformPrintln();
        return defaultIterations;
    }

    platformPrintln();
    {
        size_t selectedIterations = (size_t)atoi(buffer);
        if (selectedIterations > 0U)
        {
            return selectedIterations;
        }
    }
    return defaultIterations;
}

void setup(void)
{
    MemorySnapshot memorySnapshot;
    EnergyProfile energyProfile;
    BenchmarkRunner runner;
    char selection[96];
    BenchmarkOutputMode outputMode = DetailedAndSummary;
    size_t messageSizeCount = 0U;
    const size_t* messageSizes;
    size_t selectedMessageSize;
    size_t selectedIterations;
    size_t filteredMessageSizes[1];
    static const BenchmarkRegistration registrations[] = {
#if defined(BENCHMARK_INCLUDE_AES)
        {"aes", "aes", createAes128Algorithm, 128U, "TinyCrypt AES-128", "AES-128", false},
#endif
#if defined(BENCHMARK_INCLUDE_CMAC)
        {"cmac", "cmac", createCmac128Algorithm, 128U, "TinyCrypt AES-CMAC", "AES-CMAC", false},
#endif
#if defined(BENCHMARK_INCLUDE_ASCON)
        {"ascon", "ascon", createAsconMacAlgorithm, 128U, "Official Ascon-Mac opt8 reference", "Ascon-MAC", false},
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH24) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {"siphash24", "siphash24", createSipHash24Algorithm, 64U, "Audited SipHash-2-4 reference implementation", "SipHash-2-4", false},
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH128) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {"siphash128", "siphash128", createSipHash128Algorithm, 128U, "Audited SipHash-128 reference implementation", "SipHash-128", false},
#endif
#if defined(BENCHMARK_INCLUDE_SIPHASH48_128) || defined(BENCHMARK_INCLUDE_SIPHASH)
        {"siphash48_128", "siphash48_128", createSipHash48_128Algorithm, 128U, "Audited SipHash-4-8-128 reference implementation", "SipHash-4-8-128", false},
#endif
#if defined(BENCHMARK_INCLUDE_KMAC)
        {"kmac64", "kmac", createKmac128_64Algorithm, 64U, "XKCP KMAC128", "KMAC128-64", true},
        {"kmac96", "kmac", createKmac128_96Algorithm, 96U, "XKCP KMAC128", "KMAC128-96", true},
        {"kmac128", "kmac", createKmac128_128Algorithm, 128U, "XKCP KMAC128", "KMAC128-128", true},
        {"kmac256", "kmac", createKmac128_256Algorithm, 256U, "XKCP KMAC128", "KMAC128-256", true},
#endif
#if defined(BENCHMARK_INCLUDE_BLAKE3)
        {"blake364", "blake3", createBlake3Keyed64Algorithm, 64U, "Official BLAKE3 keyed mode", "BLAKE3-64", true},
        {"blake396", "blake3", createBlake3Keyed96Algorithm, 96U, "Official BLAKE3 keyed mode", "BLAKE3-96", true},
        {"blake3128", "blake3", createBlake3Keyed128Algorithm, 128U, "Official BLAKE3 keyed mode", "BLAKE3-128", true},
        {"blake3256", "blake3", createBlake3Keyed256Algorithm, 256U, "Official BLAKE3 keyed mode", "BLAKE3-256", true},
#elif defined(BENCHMARK_INCLUDE_BLAKE3_128)
        {"blake3128", "blake3", createBlake3Keyed128Algorithm, 128U, "Official BLAKE3 keyed mode", "BLAKE3-128", true},
#endif
    };

    platformInit(getBenchmarkSerialBaudRate());
    while (!platformSerialReady())
    {
    }

    platformDelay(500);
    platformPrintln();
    platformPrintlnText("Embedded Crypto Benchmark Suite");
    platformPrint("Target: ");
    platformPrintlnText(getBenchmarkTargetName());
    platformPrintln();

    memorySnapshot = captureMemorySnapshot();
    energyProfile.supplyVoltageVolts = BENCHMARK_SUPPLY_VOLTAGE_VOLTS;
    energyProfile.activeCurrentAmps = BENCHMARK_ACTIVE_CURRENT_MA / 1000.0;
    benchmarkRunnerInit(&runner, &memorySnapshot, &energyProfile);

    memset(selection, 0, sizeof(selection));
    readSelection(registrations, sizeof(registrations) / sizeof(registrations[0]), selection, sizeof(selection));

    if (countSelectedBenchmarks(registrations, sizeof(registrations) / sizeof(registrations[0]), selection) == 0U)
    {
        platformPrintlnText("No benchmark matched the selection. Falling back to all.");
        strncpy(selection, "all", sizeof(selection) - 1U);
        selection[sizeof(selection) - 1U] = '\0';
    }

    readOutputMode(&outputMode);

    messageSizes = getDefaultBenchmarkMessageSizes(&messageSizeCount);
    selectedMessageSize = readMessageSizeSelection(messageSizes, messageSizeCount);
    selectedIterations = readIterationSelection();
    filteredMessageSizes[0] = selectedMessageSize;

    runSuite(
        &runner,
        registrations,
        sizeof(registrations) / sizeof(registrations[0]),
        filteredMessageSizes,
        1U,
        selection,
        outputMode,
        selectedIterations);

    platformPrintlnText("Benchmark suite completed.");
}

void loop(void)
{
}
