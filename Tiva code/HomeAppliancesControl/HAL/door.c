#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "dio.h"
#include "door.h"
#include "systick.h"

#define PA4_BIT (1U << 4)

static volatile uint8_t edgeSeen = 0;
static volatile uint32_t lastEdgeMs = 0;
static uint8_t stableState;

void Door_Init(void)
{
    DIO_Init(DOOR_PORT, DOOR_PIN, INPUT);

    DIO_SetPUR(DOOR_PORT, DOOR_PIN, ENABLE);

    GPIO_PORTA_IS_R &= ~PA4_BIT;
    GPIO_PORTA_IBE_R |= PA4_BIT;

    GPIO_PORTA_ICR_R = PA4_BIT;
    GPIO_PORTA_IM_R |= PA4_BIT;

    NVIC_EN0_R |= (1U << 0);

    stableState = DIO_ReadPin(DOOR_PORT, DOOR_PIN);
}

void GPIOPortA_Handler(void)
{
    GPIO_PORTA_ICR_R = PA4_BIT;

    lastEdgeMs = Millis();
    edgeSeen = 1;
}

uint8_t Door_Update(uint32_t nowMs)
{
    uint8_t raw;

    if(edgeSeen &&
       ((nowMs - lastEdgeMs) >= DOOR_DEBOUNCE_MS))
    {
        edgeSeen = 0;

        raw = DIO_ReadPin(DOOR_PORT, DOOR_PIN);

        if(raw != stableState)
        {
            stableState = raw;
            return 1;
        }
    }

    return 0;
}

uint8_t Door_GetState(void)
{
    return (stableState == 1) ?
        DOOR_OPEN : DOOR_CLOSED;
}