#if defined(ARDUINO_ARCH_STM32)

void setup(void);
void loop(void);

int main(void)
{
    setup();
    while (1)
    {
        loop();
    }
}

#endif
