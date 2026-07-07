#include "platform_io.h"

#include <string.h>

#if defined(ARDUINO_ARCH_STM32)
#include "stm32l0xx_hal.h"
#elif defined(ESP8266)
#include <c_types.h>
#include <ets_sys.h>
#include <esp8266_undocumented.h>
#include <user_interface.h>
#include <uart_register.h>
extern int uart_rx_one_char(uint8_t* byte);
extern int uart_tx_one_char(char byte);
static bool gEspHasPendingByte = false;
static uint8_t gEspPendingByte = 0U;
static bool gEspSerialInitialized = false;
#elif defined(ARDUINO_ARCH_AVR)
#include <avr/io.h>
#endif

static void platformWriteBytes(const char* text, size_t length);
static void platformWriteUnsignedInternal(unsigned long value);

#if defined(ARDUINO_ARCH_STM32)
static UART_HandleTypeDef gUartHandle;
static bool gSerialInitialized = false;
static uint8_t gRxBuffer[64];
static size_t gRxHead = 0U;
static size_t gRxTail = 0U;

static void systemClockConfig(void)
{
    RCC_OscInitTypeDef oscInit;
    RCC_ClkInitTypeDef clkInit;

    memset(&oscInit, 0, sizeof(oscInit));
    memset(&clkInit, 0, sizeof(clkInit));

    oscInit.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    oscInit.HSIState = RCC_HSI_ON;
    oscInit.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    oscInit.PLL.PLLState = RCC_PLL_ON;
    oscInit.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    oscInit.PLL.PLLDIV = RCC_PLLDIV_2;
    oscInit.PLL.PLLMUL = RCC_PLLMUL_4;
    if (HAL_RCC_OscConfig(&oscInit) != HAL_OK)
    {
        while (1)
        {
        }
    }

    clkInit.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
    clkInit.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clkInit.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clkInit.APB1CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clkInit, FLASH_LATENCY_1) != HAL_OK)
    {
        while (1)
        {
        }
    }
}

static void gpioUartInit(void)
{
    GPIO_InitTypeDef gpioInit;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    memset(&gpioInit, 0, sizeof(gpioInit));
    gpioInit.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    gpioInit.Mode = GPIO_MODE_AF_PP;
    gpioInit.Pull = GPIO_PULLUP;
    gpioInit.Speed = GPIO_SPEED_FREQ_HIGH;
    gpioInit.Alternate = GPIO_AF4_USART2;
    HAL_GPIO_Init(GPIOA, &gpioInit);
}

static void uartInit(unsigned long baudRate)
{
    __HAL_RCC_USART2_CLK_ENABLE();
    gpioUartInit();

    memset(&gUartHandle, 0, sizeof(gUartHandle));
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
        while (1)
        {
        }
    }
}

static void pollRx(void)
{
    uint8_t byte = 0U;
    while (((gRxHead + 1U) % sizeof(gRxBuffer)) != gRxTail)
    {
        if (HAL_UART_Receive(&gUartHandle, &byte, 1U, 0U) != HAL_OK)
        {
            break;
        }
        gRxBuffer[gRxHead] = byte;
        gRxHead = (gRxHead + 1U) % sizeof(gRxBuffer);
    }
}
#endif

void platformInit(unsigned long baudRate)
{
#if defined(ARDUINO_ARCH_STM32)
    if (!gSerialInitialized)
    {
        HAL_Init();
        systemClockConfig();
        uartInit(baudRate);
        gSerialInitialized = true;
    }
#elif defined(ESP8266)
    if (!gEspSerialInitialized)
    {
        uartAttach();
        Uart_Init(0U);
        uart_buff_switch(0U);
        ets_install_uart_printf();
        gEspSerialInitialized = true;
    }
    rom_uart_div_modify(0U, UART_CLK_FREQ / baudRate);
#elif defined(ARDUINO_ARCH_AVR)
    const unsigned long ubrr = ((F_CPU / 16UL) / baudRate) - 1UL;
    UBRR0H = (uint8_t)(ubrr >> 8U);
    UBRR0L = (uint8_t)(ubrr & 0xFFU);
    UCSR0A = 0U;
    UCSR0B = _BV(RXEN0) | _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
#endif
}

bool platformSerialReady(void)
{
#if defined(ARDUINO_ARCH_STM32)
    return gSerialInitialized;
#else
    return true;
#endif
}

int platformSerialAvailable(void)
{
#if defined(ARDUINO_ARCH_STM32)
    pollRx();
    return gRxHead >= gRxTail ?
               (int)(gRxHead - gRxTail) :
               (int)((sizeof(gRxBuffer) - gRxTail) + gRxHead);
#elif defined(ESP8266)
    if (gEspHasPendingByte)
    {
        return 1;
    }
    if (uart_rx_one_char(&gEspPendingByte) == 0)
    {
        gEspHasPendingByte = true;
        return 1;
    }
    return 0;
#elif defined(ARDUINO_ARCH_AVR)
    return (UCSR0A & _BV(RXC0)) != 0 ? 1 : 0;
#else
    return 0;
#endif
}

int platformSerialRead(void)
{
#if defined(ARDUINO_ARCH_STM32)
    pollRx();
    if (gRxHead == gRxTail)
    {
        return -1;
    }

    {
        uint8_t byte = gRxBuffer[gRxTail];
        gRxTail = (gRxTail + 1U) % sizeof(gRxBuffer);
        return (int)byte;
    }
#elif defined(ESP8266)
    if (gEspHasPendingByte)
    {
        gEspHasPendingByte = false;
        return (int)gEspPendingByte;
    }
    return uart_rx_one_char(&gEspPendingByte) == 0 ? (int)gEspPendingByte : -1;
#elif defined(ARDUINO_ARCH_AVR)
    if ((UCSR0A & _BV(RXC0)) == 0)
    {
        return -1;
    }
    return (int)UDR0;
#else
    return -1;
#endif
}

unsigned long platformMillis(void)
{
#if defined(ARDUINO_ARCH_STM32)
    return HAL_GetTick();
#else
    return millis();
#endif
}

uint32_t platformMicros(void)
{
#if defined(ARDUINO_ARCH_STM32)
    uint32_t tick;
    uint32_t systick;
    uint32_t load;
    uint32_t ticksPerMicro;
    uint32_t elapsedTicks;

    if (!gSerialInitialized)
    {
        return 0U;
    }

    do
    {
        tick = HAL_GetTick();
        systick = SysTick->VAL;
    } while (tick != HAL_GetTick());

    load = SysTick->LOAD + 1U;
    ticksPerMicro = HAL_RCC_GetHCLKFreq() / 1000000U;
    elapsedTicks = load - systick;
    return (tick * 1000UL) + (elapsedTicks / ticksPerMicro);
#else
    return (uint32_t)micros();
#endif
}

void platformDelay(unsigned long ms)
{
#if defined(ARDUINO_ARCH_STM32)
    HAL_Delay(ms);
#else
    delay(ms);
#endif
}

void platformYield(void)
{
#if defined(ARDUINO_ARCH_STM32)
    return;
#else
    yield();
#endif
}

void platformPrint(const char* text)
{
    platformWriteBytes(text, strlen(text));
}

void platformPrintChar(char value)
{
    platformWriteBytes(&value, 1U);
}

void platformPrintUnsigned(unsigned long value)
{
    platformWriteUnsignedInternal(value);
}

void platformPrintSigned(long value)
{
    if (value < 0L)
    {
        platformWriteBytes("-", 1U);
        platformWriteUnsignedInternal((unsigned long)(-value));
        return;
    }

    platformWriteUnsignedInternal((unsigned long)value);
}

void platformPrintDouble(double value, int digits)
{
    unsigned long integerPart;
    double fraction;
    unsigned long scale = 1UL;
    unsigned long fractionalPart;
    char buffer[16];
    int i;

    if (value < 0.0)
    {
        platformWriteBytes("-", 1U);
        value = -value;
    }

    integerPart = (unsigned long)value;
    platformWriteUnsignedInternal(integerPart);

    if (digits <= 0)
    {
        return;
    }

    platformWriteBytes(".", 1U);
    for (i = 0; i < digits; ++i)
    {
        scale *= 10UL;
    }

    fraction = value - (double)integerPart;
    fractionalPart = (unsigned long)((fraction * scale) + 0.5);
    if (fractionalPart >= scale)
    {
        fractionalPart = scale - 1UL;
    }

    for (i = digits - 1; i >= 0; --i)
    {
        buffer[i] = (char)('0' + (fractionalPart % 10UL));
        fractionalPart /= 10UL;
    }
    platformWriteBytes(buffer, (size_t)digits);
}

void platformPrintln(void)
{
    platformWriteBytes("\r\n", 2U);
}

void platformPrintlnText(const char* text)
{
    platformPrint(text);
    platformPrintln();
}

static void platformWriteBytes(const char* text, size_t length)
{
    if (length == 0U)
    {
        return;
    }

#if defined(ARDUINO_ARCH_STM32)
    HAL_UART_Transmit(&gUartHandle, (uint8_t*)text, (uint16_t)length, HAL_MAX_DELAY);
#elif defined(ESP8266)
    size_t index;
    for (index = 0U; index < length; ++index)
    {
        uart_tx_one_char(text[index]);
    }
#elif defined(ARDUINO_ARCH_AVR)
    size_t index;
    for (index = 0U; index < length; ++index)
    {
        while ((UCSR0A & _BV(UDRE0)) == 0)
        {
        }
        UDR0 = (uint8_t)text[index];
    }
#else
    (void)text;
    (void)length;
#endif
}

static void platformWriteUnsignedInternal(unsigned long value)
{
    char buffer[16];
    size_t index = sizeof(buffer);

    do
    {
        buffer[--index] = (char)('0' + (value % 10UL));
        value /= 10UL;
    } while (value > 0UL);

    platformWriteBytes(&buffer[index], sizeof(buffer) - index);
}
