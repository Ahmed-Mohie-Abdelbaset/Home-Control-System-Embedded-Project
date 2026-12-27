#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "dio.h"

#define GPIO_LOCK_KEY 0x4C4F434B

static volatile uint32_t *GetData(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_DATA_R;
        case PORTB: return &GPIO_PORTB_DATA_R;
        case PORTC: return &GPIO_PORTC_DATA_R;
        case PORTD: return &GPIO_PORTD_DATA_R;
        case PORTE: return &GPIO_PORTE_DATA_R;
        default:    return &GPIO_PORTF_DATA_R;
    }
}

static volatile uint32_t *GetDir(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_DIR_R;
        case PORTB: return &GPIO_PORTB_DIR_R;
        case PORTC: return &GPIO_PORTC_DIR_R;
        case PORTD: return &GPIO_PORTD_DIR_R;
        case PORTE: return &GPIO_PORTE_DIR_R;
        default:    return &GPIO_PORTF_DIR_R;
    }
}

static volatile uint32_t *GetDen(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_DEN_R;
        case PORTB: return &GPIO_PORTB_DEN_R;
        case PORTC: return &GPIO_PORTC_DEN_R;
        case PORTD: return &GPIO_PORTD_DEN_R;
        case PORTE: return &GPIO_PORTE_DEN_R;
        default:    return &GPIO_PORTF_DEN_R;
    }
}

static volatile uint32_t *GetAfsel(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_AFSEL_R;
        case PORTB: return &GPIO_PORTB_AFSEL_R;
        case PORTC: return &GPIO_PORTC_AFSEL_R;
        case PORTD: return &GPIO_PORTD_AFSEL_R;
        case PORTE: return &GPIO_PORTE_AFSEL_R;
        default:    return &GPIO_PORTF_AFSEL_R;
    }
}

static volatile uint32_t *GetPur(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_PUR_R;
        case PORTB: return &GPIO_PORTB_PUR_R;
        case PORTC: return &GPIO_PORTC_PUR_R;
        case PORTD: return &GPIO_PORTD_PUR_R;
        case PORTE: return &GPIO_PORTE_PUR_R;
        default:    return &GPIO_PORTF_PUR_R;
    }
}

static volatile uint32_t *GetPdr(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_PDR_R;
        case PORTB: return &GPIO_PORTB_PDR_R;
        case PORTC: return &GPIO_PORTC_PDR_R;
        case PORTD: return &GPIO_PORTD_PDR_R;
        case PORTE: return &GPIO_PORTE_PDR_R;
        default:    return &GPIO_PORTF_PDR_R;
    }
}

static volatile uint32_t *GetLock(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_LOCK_R;
        case PORTB: return &GPIO_PORTB_LOCK_R;
        case PORTC: return &GPIO_PORTC_LOCK_R;
        case PORTD: return &GPIO_PORTD_LOCK_R;
        case PORTE: return &GPIO_PORTE_LOCK_R;
        default:    return &GPIO_PORTF_LOCK_R;
    }
}

static volatile uint32_t *GetCr(uint8_t port)
{
    switch(port) {
        case PORTA: return &GPIO_PORTA_CR_R;
        case PORTB: return &GPIO_PORTB_CR_R;
        case PORTC: return &GPIO_PORTC_CR_R;
        case PORTD: return &GPIO_PORTD_CR_R;
        case PORTE: return &GPIO_PORTE_CR_R;
        default:    return &GPIO_PORTF_CR_R;
    }
}

void DIO_Init(uint8_t port, uint8_t pin, uint8_t direction)
{
    volatile uint32_t delay;
    uint32_t mask = 1U << pin;

    SYSCTL_RCGCGPIO_R |= (1U << port);
    delay = SYSCTL_RCGCGPIO_R;
    (void)delay;

    *GetLock(port) = GPIO_LOCK_KEY;
    *GetCr(port) |= mask;

    *GetAfsel(port) &= ~mask;

    if(port == PORTC || port == PORTD) {
        volatile uint32_t *amsel =
            (volatile uint32_t *)(
                port == PORTC ? 0x40006528 : 0x40007528);
        *amsel &= ~mask;
    }

    if(direction == OUTPUT)
        *GetDir(port) |= mask;
    else
        *GetDir(port) &= ~mask;

    *GetDen(port) |= mask;

    *GetLock(port) = 0;
}

void DIO_WritePin(uint8_t port, uint8_t pin, uint8_t value)
{
    if(value)
        *GetData(port) |= (1U << pin);
    else
        *GetData(port) &= ~(1U << pin);
}

uint8_t DIO_ReadPin(uint8_t port, uint8_t pin)
{
    return ((*GetData(port) & (1U << pin)) != 0);
}

void DIO_TogglePin(uint8_t port, uint8_t pin)
{
    *GetData(port) ^= (1U << pin);
}

void DIO_SetPUR(uint8_t port, uint8_t pin, uint8_t enable)
{
    if(enable)
        *GetPur(port) |= (1U << pin);
    else
        *GetPur(port) &= ~(1U << pin);
}

void DIO_SetPDR(uint8_t port, uint8_t pin, uint8_t enable)
{
    if(enable)
        *GetPdr(port) |= (1U << pin);
    else
        *GetPdr(port) &= ~(1U << pin);
}