#include "benchmark.h"
#include "platform_io.h"
#include "timer.h"

#ifndef BENCHMARK_SUPPLY_VOLTAGE_VOLTS
#define BENCHMARK_SUPPLY_VOLTAGE_VOLTS 3.3
#endif

#ifndef BENCHMARK_ACTIVE_CURRENT_MA
#define BENCHMARK_ACTIVE_CURRENT_MA 80.0
#endif

void setup(void)
{
    MemorySnapshot memorySnapshot;

    platformInit(getBenchmarkSerialBaudRate());
    while (!platformSerialReady())
    {
    }

    platformDelay(500);
    platformPrintln();
    platformPrintlnText("Embedded Crypto Benchmark Suite");
    platformPrint("Target: ");
    platformPrintlnText(getBenchmarkTargetName());
    platformPrintlnText("Baseline build without algorithm adapters");
    platformPrintln();

    memorySnapshot = captureMemorySnapshot();

    platformPrint("Flash usage        : ");
    if (memorySnapshot.flashUsageAvailable)
    {
        platformPrintUnsigned((unsigned long)memorySnapshot.flashUsageBytes);
        platformPrintlnText(" Bytes");
    }
    else
    {
        platformPrintlnText("N/A on this target");
    }

    platformPrint("RAM usage          : ");
    if (memorySnapshot.ramUsageAvailable)
    {
        platformPrintUnsigned((unsigned long)memorySnapshot.ramUsageBytes);
        platformPrintlnText(" Bytes");
    }
    else
    {
        platformPrintlnText("N/A on this target");
    }

    platformPrint("Energy model       : ");
    platformPrintDouble(BENCHMARK_SUPPLY_VOLTAGE_VOLTS, 2);
    platformPrint(" V, ");
    platformPrintDouble(BENCHMARK_ACTIVE_CURRENT_MA, 2);
    platformPrintlnText(" mA");
}

void loop(void)
{
}
