#if defined(ARDUINO_ARCH_STM32)

extern void setup();
extern void loop();

int main()
{
    setup();
    while (true)
    {
        loop();
    }
}

#endif
