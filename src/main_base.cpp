#include <Arduino.h>

#include "benchmark.h"
#include "timer.h"

#ifndef BENCHMARK_SUPPLY_VOLTAGE_VOLTS
#define BENCHMARK_SUPPLY_VOLTAGE_VOLTS 3.3
#endif

#ifndef BENCHMARK_ACTIVE_CURRENT_MA
#define BENCHMARK_ACTIVE_CURRENT_MA 80.0
#endif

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
    Serial.println(F("Baseline build without algorithm adapters"));
    Serial.println();

    const MemorySnapshot memorySnapshot = captureMemorySnapshot();

    Serial.print(F("Flash usage        : "));
    if (memorySnapshot.flashUsageAvailable)
    {
        Serial.print(memorySnapshot.flashUsageBytes);
        Serial.println(F(" Bytes"));
    }
    else
    {
        Serial.println(F("N/A on this target"));
    }
    Serial.print(F("RAM usage          : "));
    if (memorySnapshot.ramUsageAvailable)
    {
        Serial.print(memorySnapshot.ramUsageBytes);
        Serial.println(F(" Bytes"));
    }
    else
    {
        Serial.println(F("N/A on this target"));
    }
    Serial.print(F("Energy model       : "));
    Serial.print(BENCHMARK_SUPPLY_VOLTAGE_VOLTS, 2);
    Serial.print(F(" V, "));
    Serial.print(BENCHMARK_ACTIVE_CURRENT_MA, 2);
    Serial.println(F(" mA"));
}

void loop()
{
}
