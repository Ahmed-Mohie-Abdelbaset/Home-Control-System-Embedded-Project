#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "uart1.h"

#define UART_CTL_RXE       0x00000200
#define UART_CTL_TXE       0x00000100
#define UART_CTL_UARTEN    0x00000001

#define UART_FR_RXFE       0x00000010
#define UART_FR_TXFF       0x00000020

#define UART_ICR_RXIC      0x00000010
#define UART_IM_RXIM       0x00000010

#define UART_LCRH_WLEN_8   0x00000060

static volatile char rxBuffer[UART1_RX_BUFFER_SIZE];
static volatile uint8_t rxHead = 0;
static volatile uint8_t rxTail = 0;

void UART1_Init(void)
{
    volatile uint32_t delay;

    SYSCTL_RCGCUART_R |= 0x02;
    delay = SYSCTL_RCGCUART_R;

    SYSCTL_RCGCGPIO_R |= 0x02;
    delay = SYSCTL_RCGCGPIO_R;
    (void)delay;

    UART1_CTL_R &= ~UART_CTL_UARTEN;

    UART1_IBRD_R = 104;
    UART1_FBRD_R = 11;

    UART1_LCRH_R = UART_LCRH_WLEN_8;

    GPIO_PORTB_AFSEL_R |= 0x03;

    GPIO_PORTB_PCTL_R =
        (GPIO_PORTB_PCTL_R & 0xFFFFFF00) | 0x00000011;

    GPIO_PORTB_DEN_R |= 0x03;
    GPIO_PORTB_AMSEL_R &= ~0x03;

    UART1_ICR_R = UART_ICR_RXIC;
    UART1_IM_R |= UART_IM_RXIM;

    NVIC_EN0_R |= (1U << 6);

    UART1_CTL_R =
        UART_CTL_UARTEN | UART_CTL_TXE | UART_CTL_RXE;
}

void UART1_Handler(void)
{
    uint8_t next;
    char c;

    while((UART1_FR_R & UART_FR_RXFE) == 0)
    {
        c = (char)(UART1_DR_R & 0xFF);

        next = (uint8_t)(
            (rxHead + 1) % UART1_RX_BUFFER_SIZE);

        if(next != rxTail)
        {
            rxBuffer[rxHead] = c;
            rxHead = next;
        }
    }

    UART1_ICR_R = UART_ICR_RXIC;
}

void UART1_SendChar(char data)
{
    while((UART1_FR_R & UART_FR_TXFF) != 0);

    UART1_DR_R = data;
}

void UART1_SendString(const char *str)
{
    while(*str != '\0')
    {
        UART1_SendChar(*str);
        str++;
    }
}

uint8_t UART1_IsDataAvailable(void)
{
    return (rxHead != rxTail) ? 1 : 0;
}

char UART1_ReadChar(void)
{
    char c = rxBuffer[rxTail];

    rxTail = (uint8_t)(
        (rxTail + 1) % UART1_RX_BUFFER_SIZE);

    return c;
}