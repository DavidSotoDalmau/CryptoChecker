#include "timer.h"

#include <stdbool.h>
#include <stdint.h>

#include "platform_io.h"

#if defined(ARDUINO_ARCH_AVR)
static const size_t kMessageSizesAvr[] = {8U, 16U, 32U};
#elif defined(ARDUINO_ARCH_STM32)
static const size_t kMessageSizesStm32[] = {32U, 64U, 128U};
#else
static const size_t kMessageSizesDefault[] = {8U, 16U, 32U, 64U, 128U};
#endif

#if defined(ESP8266)
extern uint32_t _data_start;
extern uint32_t _data_end;
extern uint32_t _bss_start;
extern uint32_t _bss_end;
#elif defined(ARDUINO_ARCH_AVR)
extern uint8_t __data_start;
extern uint8_t __data_end;
extern uint8_t __bss_start;
extern uint8_t __bss_end;
#endif

uint32_t benchmarkNowMicros(void)
{
    return platformMicros();
}

const char* getBenchmarkTargetName(void)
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

unsigned long getBenchmarkSerialBaudRate(void)
{
    return 115200UL;
}

size_t getDefaultBenchmarkIterations(void)
{
#if defined(ARDUINO_ARCH_AVR)
    return 250U;
#elif defined(ARDUINO_ARCH_STM32)
    return 1000U;
#else
    return 10000U;
#endif
}

size_t getDefaultBenchmarkWarmupIterations(void)
{
#if defined(ARDUINO_ARCH_AVR)
    return 20U;
#elif defined(ARDUINO_ARCH_STM32)
    return 50U;
#else
    return 100U;
#endif
}

const size_t* getDefaultBenchmarkMessageSizes(size_t* count)
{
#if defined(ARDUINO_ARCH_AVR)
    if (count != NULL)
    {
        *count = sizeof(kMessageSizesAvr) / sizeof(kMessageSizesAvr[0]);
    }
    return kMessageSizesAvr;
#elif defined(ARDUINO_ARCH_STM32)
    if (count != NULL)
    {
        *count = sizeof(kMessageSizesStm32) / sizeof(kMessageSizesStm32[0]);
    }
    return kMessageSizesStm32;
#else
    if (count != NULL)
    {
        *count = sizeof(kMessageSizesDefault) / sizeof(kMessageSizesDefault[0]);
    }
    return kMessageSizesDefault;
#endif
}

void servicePlatformBackground(size_t iteration)
{
#if defined(ESP8266)
    if ((iteration % 32U) == 0U)
    {
        platformYield();
    }
#elif defined(ESP32)
    if ((iteration % 64U) == 0U)
    {
        platformYield();
    }
#else
    (void)iteration;
#endif
}

size_t getStaticRamUsageBytes(void)
{
#if defined(ESP8266)
    const size_t dataBytes = (size_t)((uintptr_t)&_data_end - (uintptr_t)&_data_start);
    const size_t bssBytes = (size_t)((uintptr_t)&_bss_end - (uintptr_t)&_bss_start);
    return dataBytes + bssBytes;
#elif defined(ARDUINO_ARCH_AVR)
    const size_t dataBytes = (size_t)((uintptr_t)&__data_end - (uintptr_t)&__data_start);
    const size_t bssBytes = (size_t)((uintptr_t)&__bss_end - (uintptr_t)&__bss_start);
    return dataBytes + bssBytes;
#else
    return 0U;
#endif
}

size_t getSketchFlashUsageBytes(void)
{
    return 0U;
}

MemorySnapshot captureMemorySnapshot(void)
{
    MemorySnapshot snapshot;

    snapshot.flashUsageBytes = getSketchFlashUsageBytes();
    snapshot.ramUsageBytes = getStaticRamUsageBytes();
#if defined(ARDUINO_ARCH_AVR)
    snapshot.flashUsageAvailable = false;
    snapshot.ramUsageAvailable = true;
#elif defined(ESP8266)
    snapshot.flashUsageAvailable = false;
    snapshot.ramUsageAvailable = true;
#else
    snapshot.flashUsageAvailable = false;
    snapshot.ramUsageAvailable = snapshot.ramUsageBytes != 0U;
#endif
    return snapshot;
}
