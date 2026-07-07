#include <Arduino.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "benchmark.h"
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
    !defined(BENCHMARK_INCLUDE_SIPHASH48_128) && \
    !defined(BENCHMARK_INCLUDE_SIPHASH128) && !defined(BENCHMARK_INCLUDE_SIPHASH) && \
    !defined(BENCHMARK_INCLUDE_KMAC) && !defined(BENCHMARK_INCLUDE_BLAKE3) && \
    !defined(BENCHMARK_INCLUDE_BLAKE3_128)
#define BENCHMARK_INCLUDE_AES
#define BENCHMARK_INCLUDE_CMAC
#define BENCHMARK_INCLUDE_ASCON
#define BENCHMARK_INCLUDE_SIPHASH24
#define BENCHMARK_INCLUDE_SIPHASH128
#define BENCHMARK_INCLUDE_SIPHASH48_128
#define BENCHMARK_INCLUDE_KMAC
#define BENCHMARK_INCLUDE_BLAKE3
#endif

#if defined(BENCHMARK_INCLUDE_AES)
CryptoAlgorithm& createAes128Algorithm();
#endif
#if defined(BENCHMARK_INCLUDE_CMAC)
CryptoAlgorithm& createCmac128Algorithm();
#endif
#if defined(BENCHMARK_INCLUDE_ASCON)
CryptoAlgorithm& createAsconMacAlgorithm();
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
#if defined(BENCHMARK_INCLUDE_KMAC)
CryptoAlgorithm& createKmac128_64Algorithm();
CryptoAlgorithm& createKmac128_96Algorithm();
CryptoAlgorithm& createKmac128_128Algorithm();
CryptoAlgorithm& createKmac128_256Algorithm();
#endif
#if defined(BENCHMARK_INCLUDE_BLAKE3) || defined(BENCHMARK_INCLUDE_BLAKE3_128)
CryptoAlgorithm& createBlake3Keyed64Algorithm();
CryptoAlgorithm& createBlake3Keyed96Algorithm();
CryptoAlgorithm& createBlake3Keyed128Algorithm();
CryptoAlgorithm& createBlake3Keyed256Algorithm();
#endif

namespace
{
#if defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_STM32)
constexpr size_t kMaxSummaryEntries = 16U;
#else
constexpr size_t kMaxSummaryEntries = 96U;
#endif
static BenchmarkSummaryEntry gSummaryEntries[kMaxSummaryEntries];

struct BenchmarkRegistration
{
    const char* selectorId;
    const char* selectorGroup;
    CryptoAlgorithm& (*factory)();
    size_t configuredOutputBits;
    const char* implementationName;
    const char* summaryColumnLabel;
    bool supportsVariableOutput;
};

struct SelectorOption
{
    char key;
    const char* token;
    const char* description;
};

struct OutputModeOption
{
    char key;
    const char* token;
    const char* description;
    BenchmarkOutputMode mode;
};

struct MessageSizeOption
{
    char key;
    size_t sizeBytes;
};

struct IterationOption
{
    char key;
    size_t iterations;
};

void normalizeSelection(char* text)
{
    for (size_t i = 0; text[i] != '\0'; ++i)
    {
        text[i] = static_cast<char>(tolower(static_cast<unsigned char>(text[i])));
    }
}

bool tokenMatchesRegistration(
    const BenchmarkRegistration& registration,
    const char* token)
{
    return strcmp(token, registration.selectorId) == 0 ||
           strcmp(token, registration.selectorGroup) == 0;
}

template <size_t N>
bool optionIsAvailable(
    const BenchmarkRegistration (&benchmarkRegistrations)[N],
    const char* token)
{
    for (size_t i = 0; i < N; ++i)
    {
        if (strcmp(token, benchmarkRegistrations[i].selectorId) == 0 ||
            strcmp(token, benchmarkRegistrations[i].selectorGroup) == 0)
        {
            return true;
        }
    }
    return false;
}

bool selectionIncludesRegistration(
    const BenchmarkRegistration& registration,
    const char* selection)
{
    if (selection[0] == '\0' || strcmp(selection, "all") == 0)
    {
        return true;
    }

    char buffer[96U] = {0};
    strncpy(buffer, selection, sizeof(buffer) - 1U);
    buffer[sizeof(buffer) - 1U] = '\0';
    normalizeSelection(buffer);

    char* context = nullptr;
    char* token = strtok_r(buffer, ", ", &context);
    while (token != nullptr)
    {
        if (strcmp(token, "all") == 0 || tokenMatchesRegistration(registration, token))
        {
            return true;
        }
        token = strtok_r(nullptr, ", ", &context);
    }
    return false;
}

template <size_t N>
size_t countSelectedBenchmarks(
    const BenchmarkRegistration (&benchmarkRegistrations)[N],
    const char* selection)
{
    size_t count = 0U;
    for (size_t i = 0; i < N; ++i)
    {
        if (selectionIncludesRegistration(benchmarkRegistrations[i], selection))
        {
            ++count;
        }
    }
    return count;
}

template <size_t N>
void printSelectionMenu(
    const BenchmarkRegistration (&benchmarkRegistrations)[N])
{
    static const SelectorOption kOptions[] = {
        {'a', "all", "run all benchmarks"},
        {'1', "aes", "AES-128"},
        {'2', "cmac", "AES-128 CMAC"},
        {'3', "ascon", "Ascon-MAC"},
        {'4', "siphash24", "SipHash-2-4"},
        {'5', "siphash128", "SipHash-128"},
        {'8', "siphash48_128", "SipHash-4-8-128"},
        {'6', "kmac", "KMAC128 variants"},
        {'7', "blake3", "BLAKE3 keyed variants"},
    };

    Serial.println(F("Selection menu"));
    for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
    {
        if (!optionIsAvailable(benchmarkRegistrations, kOptions[i].token))
        {
            continue;
        }
        Serial.print(F("  "));
        Serial.print(kOptions[i].key);
        Serial.print(F(" = "));
        Serial.println(kOptions[i].description);
    }
    Serial.println(F("Text commands: all, aes, cmac, ascon, siphash24, siphash128, siphash48_128, kmac, blake3"));
    Serial.println(F("Subset example: aes,siphash48_128,blake3"));
}

template <size_t N>
void resolveSelectionFromMenuKey(
    const BenchmarkRegistration (&benchmarkRegistrations)[N],
    char key,
    char* output,
    size_t outputSize)
{
    struct MenuBinding
    {
        char key;
        const char* token;
    };

    static const MenuBinding kBindings[] = {
        {'a', "all"},
        {'1', "aes"},
        {'2', "cmac"},
        {'3', "ascon"},
        {'4', "siphash24"},
        {'5', "siphash128"},
        {'8', "siphash48_128"},
        {'6', "kmac"},
        {'7', "blake3"},
    };

    for (size_t i = 0; i < sizeof(kBindings) / sizeof(kBindings[0]); ++i)
    {
        if (kBindings[i].key == key &&
            optionIsAvailable(benchmarkRegistrations, kBindings[i].token))
        {
            strncpy(output, kBindings[i].token, outputSize - 1U);
            output[outputSize - 1U] = '\0';
            return;
        }
    }

    output[0] = '\0';
}

template <size_t N>
void readSelection(
    const BenchmarkRegistration (&benchmarkRegistrations)[N],
    char* output,
    size_t outputSize)
{
    output[0] = '\0';
    printSelectionMenu(benchmarkRegistrations);
    Serial.print(F("Waiting "));
    Serial.print(BENCHMARK_SELECTION_TIMEOUT_MS);
    Serial.println(F(" ms. Default: all"));
    Serial.print(F("> "));

    char buffer[96U] = {0};
    size_t length = 0U;
    const unsigned long start = millis();

    while ((millis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        if (Serial.available() <= 0)
        {
            delay(10);
            continue;
        }

        const int raw = Serial.read();
        if (raw < 0)
        {
            continue;
        }

        const char ch = static_cast<char>(raw);
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace(static_cast<unsigned char>(ch)) && length == 0U)
        {
            char resolved[32U] = {0};
            resolveSelectionFromMenuKey(benchmarkRegistrations, static_cast<char>(tolower(ch)), resolved, sizeof(resolved));
            if (resolved[0] != '\0')
            {
                strncpy(output, resolved, outputSize - 1U);
                output[outputSize - 1U] = '\0';
                Serial.println(output);
                return;
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            Serial.print(ch);
        }
    }

    if (length == 0U)
    {
        strncpy(output, "all", outputSize - 1U);
        output[outputSize - 1U] = '\0';
        Serial.println(F("all"));
        return;
    }

    normalizeSelection(buffer);
    strncpy(output, buffer, outputSize - 1U);
    output[outputSize - 1U] = '\0';
    Serial.println();
}

template <size_t N>
void runSuite(
    BenchmarkRunner& runner,
    const BenchmarkRegistration (&benchmarkRegistrations)[N],
    const size_t* messageSizes,
    size_t messageSizeCount,
    const char* selection,
    BenchmarkOutputMode outputMode,
    size_t selectedIterations)
{
    size_t summaryEntryCount = 0U;

    for (size_t caseIndex = 0; caseIndex < N; ++caseIndex)
    {
        if (!selectionIncludesRegistration(benchmarkRegistrations[caseIndex], selection))
        {
            continue;
        }

        BenchmarkCase benchmarkCase = {
            &benchmarkRegistrations[caseIndex].factory(),
            benchmarkRegistrations[caseIndex].configuredOutputBits,
            benchmarkRegistrations[caseIndex].implementationName,
            benchmarkRegistrations[caseIndex].summaryColumnLabel,
            benchmarkRegistrations[caseIndex].supportsVariableOutput};

        for (size_t sizeIndex = 0; sizeIndex < messageSizeCount; ++sizeIndex)
        {
            BenchmarkContext context = {};
            context.key = BenchmarkData::kFixedKey;
            context.keyLength = BenchmarkData::kFixedKeyLength;
            context.message = BenchmarkData::kMessageBuffer;
            context.messageLength = messageSizes[sizeIndex];
            context.iterations = selectedIterations;
            const size_t defaultWarmupIterations = getDefaultBenchmarkWarmupIterations();
            context.warmupIterations =
                selectedIterations < defaultWarmupIterations ? selectedIterations : defaultWarmupIterations;

            const BenchmarkStats stats = runner.run(context, *benchmarkCase.algorithm);
            if (outputMode == BenchmarkOutputMode::DetailedAndSummary)
            {
                runner.printReport(benchmarkCase, context, stats);
            }

            if (summaryEntryCount < kMaxSummaryEntries)
            {
                gSummaryEntries[summaryEntryCount].benchmarkCase = benchmarkCase;
                gSummaryEntries[summaryEntryCount].context = context;
                gSummaryEntries[summaryEntryCount].stats = stats;
                ++summaryEntryCount;
            }
            delay(25);
        }
    }

    runner.printSummaryReport(gSummaryEntries, summaryEntryCount);
}

void printOutputModeMenu()
{
    static const OutputModeOption kOptions[] = {
        {'d', "detail", "one block per algorithm and size, plus summary", BenchmarkOutputMode::DetailedAndSummary},
        {'s', "summary", "summary tables only", BenchmarkOutputMode::SummaryOnly},
    };

    Serial.println(F("Output mode"));
    for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
    {
        Serial.print(F("  "));
        Serial.print(kOptions[i].key);
        Serial.print(F(" = "));
        Serial.println(kOptions[i].description);
    }
    Serial.println(F("Text commands: detail, summary"));
}

void readOutputMode(
    BenchmarkOutputMode* outputMode)
{
    static const OutputModeOption kOptions[] = {
        {'d', "detail", "one block per algorithm and size, plus summary", BenchmarkOutputMode::DetailedAndSummary},
        {'s', "summary", "summary tables only", BenchmarkOutputMode::SummaryOnly},
    };

    *outputMode = BenchmarkOutputMode::DetailedAndSummary;
    printOutputModeMenu();
    Serial.print(F("Waiting "));
    Serial.print(BENCHMARK_SELECTION_TIMEOUT_MS);
    Serial.println(F(" ms. Default: detail"));
    Serial.print(F("> "));

    char buffer[32U] = {0};
    size_t length = 0U;
    const unsigned long start = millis();

    while ((millis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        if (Serial.available() <= 0)
        {
            delay(10);
            continue;
        }

        const int raw = Serial.read();
        if (raw < 0)
        {
            continue;
        }

        const char ch = static_cast<char>(raw);
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace(static_cast<unsigned char>(ch)) && length == 0U)
        {
            const char normalized = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
            for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
            {
                if (kOptions[i].key == normalized)
                {
                    *outputMode = kOptions[i].mode;
                    Serial.println(kOptions[i].token);
                    return;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
            buffer[length] = '\0';
            Serial.print(ch);
        }
    }

    if (length == 0U)
    {
        Serial.println(F("detail"));
        return;
    }

    Serial.println();
    for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
    {
        if (strcmp(buffer, kOptions[i].token) == 0)
        {
            *outputMode = kOptions[i].mode;
            return;
        }
    }
}

bool messageSizeIsAvailable(
    const size_t* messageSizes,
    size_t messageSizeCount,
    size_t candidateSize)
{
    for (size_t i = 0; i < messageSizeCount; ++i)
    {
        if (messageSizes[i] == candidateSize)
        {
            return true;
        }
    }
    return false;
}

void printMessageSizeMenu(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    static const MessageSizeOption kOptions[] = {
        {'1', 32U},
        {'2', 64U},
        {'3', 128U},
    };

    Serial.println(F("Message size"));
    for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
    {
        if (!messageSizeIsAvailable(messageSizes, messageSizeCount, kOptions[i].sizeBytes))
        {
            continue;
        }
        Serial.print(F("  "));
        Serial.print(kOptions[i].key);
        Serial.print(F(" = "));
        Serial.print(kOptions[i].sizeBytes);
        Serial.println(F(" bytes"));
    }
    Serial.println(F("Text commands: 32, 64, 128"));
}

size_t getDefaultSelectableMessageSize(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    if (messageSizeIsAvailable(messageSizes, messageSizeCount, 32U))
    {
        return 32U;
    }
    return messageSizeCount > 0U ? messageSizes[0] : 32U;
}

size_t readMessageSizeSelection(
    const size_t* messageSizes,
    size_t messageSizeCount)
{
    static const MessageSizeOption kOptions[] = {
        {'1', 32U},
        {'2', 64U},
        {'3', 128U},
    };

    const size_t defaultSize = getDefaultSelectableMessageSize(messageSizes, messageSizeCount);
    printMessageSizeMenu(messageSizes, messageSizeCount);
    Serial.print(F("Waiting "));
    Serial.print(BENCHMARK_SELECTION_TIMEOUT_MS);
    Serial.print(F(" ms. Default: "));
    Serial.print(defaultSize);
    Serial.println(F(" bytes"));
    Serial.print(F("> "));

    char buffer[16U] = {0};
    size_t length = 0U;
    const unsigned long start = millis();

    while ((millis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        if (Serial.available() <= 0)
        {
            delay(10);
            continue;
        }

        const int raw = Serial.read();
        if (raw < 0)
        {
            continue;
        }

        const char ch = static_cast<char>(raw);
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace(static_cast<unsigned char>(ch)) && length == 0U)
        {
            for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
            {
                if (kOptions[i].key == ch &&
                    messageSizeIsAvailable(messageSizes, messageSizeCount, kOptions[i].sizeBytes))
                {
                    Serial.print(kOptions[i].sizeBytes);
                    Serial.println(F(" bytes"));
                    return kOptions[i].sizeBytes;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            Serial.print(ch);
        }
    }

    if (length == 0U)
    {
        Serial.print(defaultSize);
        Serial.println(F(" bytes"));
        return defaultSize;
    }

    Serial.println();
    const size_t selectedSize = static_cast<size_t>(atoi(buffer));
    if (messageSizeIsAvailable(messageSizes, messageSizeCount, selectedSize))
    {
        return selectedSize;
    }
    return defaultSize;
}

void printIterationMenu()
{
    static const IterationOption kOptions[] = {
        {'1', 100U},
        {'2', 1000U},
        {'3', 10000U},
    };

    Serial.println(F("Iterations"));
    for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
    {
        Serial.print(F("  "));
        Serial.print(kOptions[i].key);
        Serial.print(F(" = "));
        Serial.println(static_cast<unsigned long>(kOptions[i].iterations));
    }
    Serial.println(F("Text command: any positive integer"));
}

size_t readIterationSelection()
{
    static const IterationOption kOptions[] = {
        {'1', 100U},
        {'2', 1000U},
        {'3', 10000U},
    };

    const size_t defaultIterations = getDefaultBenchmarkIterations();
    printIterationMenu();
    Serial.print(F("Waiting "));
    Serial.print(BENCHMARK_SELECTION_TIMEOUT_MS);
    Serial.print(F(" ms. Default: "));
    Serial.println(static_cast<unsigned long>(defaultIterations));
    Serial.print(F("> "));

    char buffer[16U] = {0};
    size_t length = 0U;
    const unsigned long start = millis();

    while ((millis() - start) < BENCHMARK_SELECTION_TIMEOUT_MS)
    {
        if (Serial.available() <= 0)
        {
            delay(10);
            continue;
        }

        const int raw = Serial.read();
        if (raw < 0)
        {
            continue;
        }

        const char ch = static_cast<char>(raw);
        if (ch == '\r' || ch == '\n')
        {
            if (length == 0U)
            {
                continue;
            }
            break;
        }

        if (!isspace(static_cast<unsigned char>(ch)) && length == 0U)
        {
            for (size_t i = 0; i < sizeof(kOptions) / sizeof(kOptions[0]); ++i)
            {
                if (kOptions[i].key == ch)
                {
                    Serial.println(static_cast<unsigned long>(kOptions[i].iterations));
                    return kOptions[i].iterations;
                }
            }
        }

        if (length + 1U < sizeof(buffer))
        {
            buffer[length++] = ch;
            buffer[length] = '\0';
            Serial.print(ch);
        }
    }

    if (length == 0U)
    {
        Serial.println(static_cast<unsigned long>(defaultIterations));
        return defaultIterations;
    }

    Serial.println();
    const size_t selectedIterations = static_cast<size_t>(atoi(buffer));
    if (selectedIterations > 0U)
    {
        return selectedIterations;
    }
    return defaultIterations;
}
}  // namespace

void setup()
{
    Serial.begin(getBenchmarkSerialBaudRate());
    while (!Serial)
    {
    }

    delay(500);
    Serial.println();
    Serial.println(F("Embedded Crypto Benchmark Suite"));
    Serial.print(F("Target: "));
    Serial.println(getBenchmarkTargetName());
    Serial.println();

    const MemorySnapshot memorySnapshot = captureMemorySnapshot();
    const EnergyProfile energyProfile = {
        BENCHMARK_SUPPLY_VOLTAGE_VOLTS,
        BENCHMARK_ACTIVE_CURRENT_MA / 1000.0};
    BenchmarkRunner runner(memorySnapshot, energyProfile);

    const BenchmarkRegistration benchmarkRegistrations[] = {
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

    char selection[96U] = {0};
    readSelection(benchmarkRegistrations, selection, sizeof(selection));

    if (countSelectedBenchmarks(benchmarkRegistrations, selection) == 0U)
    {
        Serial.println(F("No benchmark matched the selection. Falling back to all."));
        strncpy(selection, "all", sizeof(selection) - 1U);
        selection[sizeof(selection) - 1U] = '\0';
    }

    BenchmarkOutputMode outputMode = BenchmarkOutputMode::DetailedAndSummary;
    readOutputMode(&outputMode);

    size_t messageSizeCount = 0U;
    const size_t* messageSizes = getDefaultBenchmarkMessageSizes(&messageSizeCount);
    const size_t selectedMessageSize = readMessageSizeSelection(messageSizes, messageSizeCount);
    const size_t selectedIterations = readIterationSelection();
    size_t filteredMessageSizes[1] = {selectedMessageSize};

    runSuite(
        runner,
        benchmarkRegistrations,
        filteredMessageSizes,
        1U,
        selection,
        outputMode,
        selectedIterations);

    Serial.println(F("Benchmark suite completed."));
}

void loop()
{
}
