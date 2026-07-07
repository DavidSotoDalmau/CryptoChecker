#include "timer.h"

#include <Arduino.h>

namespace
{
#if defined(ARDUINO_ARCH_AVR)
constexpr size_t kMessageSizes[] = {8U, 16U, 32U};
constexpr size_t kIterations = 250U;
constexpr size_t kWarmupIterations = 20U;
#elif defined(ARDUINO_ARCH_STM32)
constexpr size_t kMessageSizes[] = {32U, 64U, 128U};
constexpr size_t kIterations = 1000U;
constexpr size_t kWarmupIterations = 50U;
#else
constexpr size_t kMessageSizes[] = {8U, 16U, 32U, 64U, 128U};
constexpr size_t kIterations = 10000U;
constexpr size_t kWarmupIterations = 100U;
#endif

#if defined(ESP8266)
constexpr size_t kWatchdogYieldInterval = 32U;
#elif defined(ESP32)
constexpr size_t kWatchdogYieldInterval = 64U;
#else
constexpr size_t kWatchdogYieldInterval = 0U;
#endif
}  // namespace

#if defined(ESP8266)
extern "C" {
extern uint32_t _data_start;
extern uint32_t _data_end;
extern uint32_t _bss_start;
extern uint32_t _bss_end;
}
#elif defined(ARDUINO_ARCH_AVR)
extern "C" {
extern uint8_t __data_start;
extern uint8_t __data_end;
extern uint8_t __bss_start;
extern uint8_t __bss_end;
}
#endif

uint32_t Timer::nowMicros()
{
    return micros();
}

const char* getBenchmarkTargetName()
{
#if defined(BENCHMARK_TARGET_NAME)
    return BENCHMARK_TARGET_NAME;
#elif defined(ARDUINO_AVR_UNO)
    return "Arduino Uno (ATmega328P)";
#elif defined(ESP8266)
    return "ESP8266 NodeMCU (CH340 V3)";
#elif defined(ESP32)
    return "ESP32";
#elif defined(ARDUINO_ARCH_STM32)
    return "STM32L011K4 (Nucleo-L011K4)";
#else
    return "Generic Arduino-compatible target";
#endif
}

unsigned long getBenchmarkSerialBaudRate()
{
    return 115200UL;
}

size_t getDefaultBenchmarkIterations()
{
    return kIterations;
}

size_t getDefaultBenchmarkWarmupIterations()
{
    return kWarmupIterations;
}

const size_t* getDefaultBenchmarkMessageSizes(size_t* count)
{
    if (count != nullptr)
    {
        *count = sizeof(kMessageSizes) / sizeof(kMessageSizes[0]);
    }
    return kMessageSizes;
}

void servicePlatformBackground(size_t iteration)
{
    if (kWatchdogYieldInterval != 0U &&
        (iteration % kWatchdogYieldInterval) == 0U)
    {
        yield();
    }
}

size_t getStaticRamUsageBytes()
{
#if defined(ESP8266)
    const size_t dataBytes =
        reinterpret_cast<uintptr_t>(&_data_end) - reinterpret_cast<uintptr_t>(&_data_start);
    const size_t bssBytes =
        reinterpret_cast<uintptr_t>(&_bss_end) - reinterpret_cast<uintptr_t>(&_bss_start);
    return dataBytes + bssBytes;
#elif defined(ARDUINO_ARCH_AVR)
    const size_t dataBytes =
        reinterpret_cast<uintptr_t>(&__data_end) - reinterpret_cast<uintptr_t>(&__data_start);
    const size_t bssBytes =
        reinterpret_cast<uintptr_t>(&__bss_end) - reinterpret_cast<uintptr_t>(&__bss_start);
    return dataBytes + bssBytes;
#else
    return 0U;
#endif
}

size_t getSketchFlashUsageBytes()
{
#if defined(ESP8266)
    return static_cast<size_t>(ESP.getSketchSize());
#else
    return 0U;
#endif
}

MemorySnapshot captureMemorySnapshot()
{
    MemorySnapshot snapshot = {};
    snapshot.flashUsageBytes = getSketchFlashUsageBytes();
    snapshot.ramUsageBytes = getStaticRamUsageBytes();
#if defined(ESP8266)
    snapshot.flashUsageAvailable = true;
    snapshot.ramUsageAvailable = true;
#elif defined(ARDUINO_ARCH_AVR)
    snapshot.flashUsageAvailable = false;
    snapshot.ramUsageAvailable = true;
#else
    snapshot.flashUsageAvailable = false;
    snapshot.ramUsageAvailable = snapshot.ramUsageBytes != 0U;
#endif
    return snapshot;
}
