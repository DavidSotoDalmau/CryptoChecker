#ifndef PLATFORM_IO_H
#define PLATFORM_IO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if !defined(ARDUINO_ARCH_STM32)
#include <Arduino.h>
#endif

void platformInit(unsigned long baudRate);
bool platformSerialReady(void);
int platformSerialAvailable(void);
int platformSerialRead(void);
unsigned long platformMillis(void);
uint32_t platformMicros(void);
void platformDelay(unsigned long ms);
void platformYield(void);

void platformPrint(const char* text);
void platformPrintChar(char value);
void platformPrintUnsigned(unsigned long value);
void platformPrintSigned(long value);
void platformPrintDouble(double value, int digits);
void platformPrintln(void);
void platformPrintlnText(const char* text);

#endif
