#include <Arduino.h>

#include <string.h>

#include "stm32l0xx_hal.h"

namespace
{
UART_HandleTypeDef gUartHandle = {};
bool gSerialInitialized = false;

constexpr size_t kRxBufferSize = 64U;
uint8_t gRxBuffer[kRxBufferSize] = {0U};
size_t gRxHead = 0U;
size_t gRxTail = 0U;

void SystemClock_Config()
{
    RCC_OscInitTypeDef oscInit = {};
    RCC_ClkInitTypeDef clkInit = {};

    oscInit.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    oscInit.HSIState = RCC_HSI_ON;
    oscInit.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    oscInit.PLL.PLLState = RCC_PLL_ON;
    oscInit.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    oscInit.PLL.PLLDIV = RCC_PLLDIV_2;
    oscInit.PLL.PLLMUL = RCC_PLLMUL_4;
    if (HAL_RCC_OscConfig(&oscInit) != HAL_OK)
    {
        while (true)
        {
        }
    }

    clkInit.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                        RCC_CLOCKTYPE_PCLK1;
    clkInit.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clkInit.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clkInit.APB1CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clkInit, FLASH_LATENCY_1) != HAL_OK)
    {
        while (true)
        {
        }
    }
}

void GpioUartInit()
{
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef gpioInit = {};
    gpioInit.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    gpioInit.Mode = GPIO_MODE_AF_PP;
    gpioInit.Pull = GPIO_PULLUP;
    gpioInit.Speed = GPIO_SPEED_FREQ_HIGH;
    gpioInit.Alternate = GPIO_AF4_USART2;
    HAL_GPIO_Init(GPIOA, &gpioInit);
}

void UartInit(unsigned long baudRate)
{
    __HAL_RCC_USART2_CLK_ENABLE();
    GpioUartInit();

    gUartHandle.Instance = USART2;
    gUartHandle.Init.BaudRate = baudRate;
    gUartHandle.Init.WordLength = UART_WORDLENGTH_8B;
    gUartHandle.Init.StopBits = UART_STOPBITS_1;
    gUartHandle.Init.Parity = UART_PARITY_NONE;
    gUartHandle.Init.Mode = UART_MODE_TX_RX;
    gUartHandle.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    gUartHandle.Init.OverSampling = UART_OVERSAMPLING_16;
    gUartHandle.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    if (HAL_UART_Init(&gUartHandle) != HAL_OK)
    {
        while (true)
        {
        }
    }
}

void ensureSerialInitialized(unsigned long baudRate)
{
    if (gSerialInitialized)
    {
        return;
    }

    HAL_Init();
    SystemClock_Config();
    UartInit(baudRate);
    gSerialInitialized = true;
}

void writeBytes(const char* text, size_t length)
{
    if (length == 0U)
    {
        return;
    }

    HAL_UART_Transmit(
        &gUartHandle,
        reinterpret_cast<uint8_t*>(const_cast<char*>(text)),
        static_cast<uint16_t>(length),
        HAL_MAX_DELAY);
}

void pollRx()
{
    uint8_t byte = 0U;
    while (((gRxHead + 1U) % kRxBufferSize) != gRxTail)
    {
        if (HAL_UART_Receive(&gUartHandle, &byte, 1U, 0U) != HAL_OK)
        {
            break;
        }

        gRxBuffer[gRxHead] = byte;
        gRxHead = (gRxHead + 1U) % kRxBufferSize;
    }
}

void writeUnsigned(unsigned long value)
{
    char buffer[16U] = {0};
    size_t index = sizeof(buffer);

    do
    {
        buffer[--index] = static_cast<char>('0' + (value % 10UL));
        value /= 10UL;
    } while (value > 0UL);

    writeBytes(&buffer[index], sizeof(buffer) - index);
}

void writeSigned(long value)
{
    if (value < 0L)
    {
        writeBytes("-", 1U);
        writeUnsigned(static_cast<unsigned long>(-value));
        return;
    }

    writeUnsigned(static_cast<unsigned long>(value));
}

unsigned long powerOfTen(int exponent)
{
    unsigned long value = 1UL;
    for (int i = 0; i < exponent; ++i)
    {
        value *= 10UL;
    }
    return value;
}

void writeFixed(double value, int digits)
{
    if (value < 0.0)
    {
        writeBytes("-", 1U);
        value = -value;
    }

    const unsigned long integerPart = static_cast<unsigned long>(value);
    writeUnsigned(integerPart);

    if (digits <= 0)
    {
        return;
    }

    writeBytes(".", 1U);
    const unsigned long scale = powerOfTen(digits);
    double fraction = value - static_cast<double>(integerPart);
    unsigned long fractionalPart = static_cast<unsigned long>((fraction * scale) + 0.5);
    if (fractionalPart >= scale)
    {
        fractionalPart = scale - 1UL;
    }

    char buffer[16U] = {0};
    for (int i = digits - 1; i >= 0; --i)
    {
        buffer[i] = static_cast<char>('0' + (fractionalPart % 10UL));
        fractionalPart /= 10UL;
    }
    writeBytes(buffer, static_cast<size_t>(digits));
}
}  // namespace

HardwareSerialCompat Serial;

unsigned long millis()
{
    return HAL_GetTick();
}

unsigned long micros()
{
    if (!gSerialInitialized)
    {
        return 0UL;
    }

    uint32_t tick = 0U;
    uint32_t systick = 0U;
    do
    {
        tick = HAL_GetTick();
        systick = SysTick->VAL;
    } while (tick != HAL_GetTick());

    const uint32_t load = SysTick->LOAD + 1U;
    const uint32_t ticksPerMicro = HAL_RCC_GetHCLKFreq() / 1000000U;
    const uint32_t elapsedTicks = load - systick;
    return (tick * 1000UL) + (elapsedTicks / ticksPerMicro);
}

void delay(unsigned long ms)
{
    HAL_Delay(ms);
}

void yield()
{
}

void HardwareSerialCompat::begin(unsigned long baudRate)
{
    ensureSerialInitialized(baudRate);
}

int HardwareSerialCompat::available()
{
    pollRx();
    return gRxHead >= gRxTail ?
               static_cast<int>(gRxHead - gRxTail) :
               static_cast<int>((kRxBufferSize - gRxTail) + gRxHead);
}

int HardwareSerialCompat::read()
{
    pollRx();
    if (gRxHead == gRxTail)
    {
        return -1;
    }

    const uint8_t byte = gRxBuffer[gRxTail];
    gRxTail = (gRxTail + 1U) % kRxBufferSize;
    return byte;
}

void HardwareSerialCompat::print(const char* text)
{
    writeBytes(text, strlen(text));
}

void HardwareSerialCompat::print(char value)
{
    writeBytes(&value, 1U);
}

void HardwareSerialCompat::print(unsigned long value)
{
    writeUnsigned(value);
}

void HardwareSerialCompat::print(long value)
{
    writeSigned(value);
}

void HardwareSerialCompat::print(unsigned int value)
{
    writeUnsigned(static_cast<unsigned long>(value));
}

void HardwareSerialCompat::print(int value)
{
    writeSigned(static_cast<long>(value));
}

void HardwareSerialCompat::print(double value, int digits)
{
    writeFixed(value, digits);
}

void HardwareSerialCompat::print(const __FlashStringHelper* text)
{
    print(reinterpret_cast<const char*>(text));
}

void HardwareSerialCompat::println()
{
    print("\r\n");
}

void HardwareSerialCompat::println(const char* text)
{
    print(text);
    println();
}

void HardwareSerialCompat::println(char value)
{
    print(value);
    println();
}

void HardwareSerialCompat::println(unsigned long value)
{
    print(value);
    println();
}

void HardwareSerialCompat::println(long value)
{
    print(value);
    println();
}

void HardwareSerialCompat::println(unsigned int value)
{
    print(value);
    println();
}

void HardwareSerialCompat::println(int value)
{
    print(value);
    println();
}

void HardwareSerialCompat::println(double value, int digits)
{
    print(value, digits);
    println();
}

void HardwareSerialCompat::println(const __FlashStringHelper* text)
{
    print(text);
    println();
}

HardwareSerialCompat::operator bool() const
{
    return true;
}
