#ifndef STM32CUBE_COMPAT_ARDUINO_H
#define STM32CUBE_COMPAT_ARDUINO_H

#include <stddef.h>
#include <stdint.h>

struct __FlashStringHelper;

#define F(str_literal) (reinterpret_cast<const __FlashStringHelper*>(str_literal))

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void yield();

class HardwareSerialCompat
{
public:
    void begin(unsigned long baudRate);

    int available();
    int read();

    void print(const char* text);
    void print(char value);
    void print(unsigned long value);
    void print(long value);
    void print(unsigned int value);
    void print(int value);
    void print(double value, int digits = 2);
    void print(const __FlashStringHelper* text);

    void println();
    void println(const char* text);
    void println(char value);
    void println(unsigned long value);
    void println(long value);
    void println(unsigned int value);
    void println(int value);
    void println(double value, int digits = 2);
    void println(const __FlashStringHelper* text);

    explicit operator bool() const;
};

extern HardwareSerialCompat Serial;

#endif
