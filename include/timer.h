#ifndef TIMER_H
#define TIMER_H

#include <stddef.h>
#include <stdint.h>

#include "benchmark.h"

class Timer
{
public:
    static uint32_t nowMicros();
};

const char* getBenchmarkTargetName();
unsigned long getBenchmarkSerialBaudRate();
size_t getDefaultBenchmarkIterations();
size_t getDefaultBenchmarkWarmupIterations();
const size_t* getDefaultBenchmarkMessageSizes(size_t* count);
void servicePlatformBackground(size_t iteration);
size_t getStaticRamUsageBytes();
size_t getSketchFlashUsageBytes();
MemorySnapshot captureMemorySnapshot();

#endif
