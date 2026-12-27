
/******************************************************************************
 * File: startup_ewarm.c
 * Project: HomeAppliancesControl
 * Board: TM4C123GH6PM Tiva C LaunchPad
 * Compiler: IAR Embedded Workbench for Arm
 *
 * Description:
 * Startup code containing:
 *  - Interrupt vector table
 *  - Reset handler
 *  - Default interrupt handler
 *
 * Application interrupts:
 *  - SysTick
 *  - GPIO Port A (PA4 Door Reed Switch)
 *  - UART1 (HC-05 Bluetooth)
 ******************************************************************************/

#include <stdint.h>
#include "tm4c123gh6pm.h"

/* External IAR C runtime entry point */
extern void __iar_program_start(void);

/* Application interrupt handlers */
extern void SystickHandler(void);
extern void GPIOPortA_Handler(void);
extern void UART1_Handler(void);

/* Startup handlers */
void ResetISR(void);
static void NmiSR(void);
static void FaultISR(void);
static void IntDefaultHandler(void);

/* Stack allocation */
static uint32_t pui32Stack[128] @ ".noinit";

/* Vector table entry */
typedef union
{
    void (*pfnHandler)(void);
    uint32_t ui32Ptr;
} uVectorEntry;

/******************************************************************************
 * Interrupt Vector Table
 ******************************************************************************/

#pragma language=extended

__root const uVectorEntry __vector_table[] @ ".intvec" =
{
    /* Cortex-M4 Core Interrupts */

    { .ui32Ptr = (uint32_t)pui32Stack + sizeof(pui32Stack) },
    ResetISR,
    NmiSR,
    FaultISR,
    IntDefaultHandler,
    IntDefaultHandler,
    IntDefaultHandler,
    0,
    0,
    0,
    0,
    IntDefaultHandler,
    IntDefaultHandler,
    0,
    IntDefaultHandler,
    SystickHandler,

    /* TM4C123GH6PM Peripheral Interrupts */

    GPIOPortA_Handler,       /* 0  GPIO Port A */
    IntDefaultHandler,       /* 1  GPIO Port B */
    IntDefaultHandler,       /* 2  GPIO Port C */
    IntDefaultHandler,       /* 3  GPIO Port D */
    IntDefaultHandler,       /* 4  GPIO Port E */
    IntDefaultHandler,       /* 5  UART0 */
    UART1_Handler,           /* 6  UART1 */
    IntDefaultHandler,       /* 7  SSI0 */
    IntDefaultHandler,       /* 8  I2C0 */
    IntDefaultHandler,       /* 9  PWM Fault */
    IntDefaultHandler,       /* 10 PWM Generator 0 */
    IntDefaultHandler,       /* 11 PWM Generator 1 */
    IntDefaultHandler,       /* 12 PWM Generator 2 */
    IntDefaultHandler,       /* 13 QEI0 */
    IntDefaultHandler,       /* 14 ADC0 SS0 */
    IntDefaultHandler,       /* 15 ADC0 SS1 */
    IntDefaultHandler,       /* 16 ADC0 SS2 */
    IntDefaultHandler,       /* 17 ADC0 SS3 */
    IntDefaultHandler,       /* 18 Watchdog */
    IntDefaultHandler,       /* 19 Timer 0A */
    IntDefaultHandler,       /* 20 Timer 0B */
    IntDefaultHandler,       /* 21 Timer 1A */
    IntDefaultHandler,       /* 22 Timer 1B */
    IntDefaultHandler,       /* 23 Timer 2A */
    IntDefaultHandler,       /* 24 Timer 2B */
    IntDefaultHandler,       /* 25 Analog Comparator 0 */
    IntDefaultHandler,       /* 26 Analog Comparator 1 */
    IntDefaultHandler,       /* 27 Analog Comparator 2 */
    IntDefaultHandler,       /* 28 System Control */
    IntDefaultHandler,       /* 29 Flash Control */
    IntDefaultHandler,       /* 30 GPIO Port F */

    /* Remaining peripheral vectors */

    IntDefaultHandler,       /* GPIO Port G */
    IntDefaultHandler,       /* GPIO Port H */
    IntDefaultHandler,       /* UART2 */
    IntDefaultHandler,       /* SSI1 */
    IntDefaultHandler,       /* Timer 3A */
    IntDefaultHandler,       /* Timer 3B */
    IntDefaultHandler,       /* I2C1 */
    IntDefaultHandler,       /* QEI1 */
    IntDefaultHandler,       /* CAN0 */
    IntDefaultHandler,       /* CAN1 */
    0,
    0,
    IntDefaultHandler,       /* Hibernate */
    IntDefaultHandler,       /* USB0 */
    IntDefaultHandler,       /* PWM Generator 3 */
    IntDefaultHandler,       /* uDMA Software */
    IntDefaultHandler,       /* uDMA Error */
    IntDefaultHandler,       /* ADC1 SS0 */
    IntDefaultHandler,       /* ADC1 SS1 */
    IntDefaultHandler,       /* ADC1 SS2 */
    IntDefaultHandler,       /* ADC1 SS3 */
    0,
    0,
    IntDefaultHandler,       /* GPIO Port J */
    IntDefaultHandler,       /* GPIO Port K */
    IntDefaultHandler,       /* GPIO Port L */
    IntDefaultHandler,       /* SSI2 */
    IntDefaultHandler,       /* SSI3 */
    IntDefaultHandler,       /* UART3 */
    IntDefaultHandler,       /* UART4 */
    IntDefaultHandler,       /* UART5 */
    IntDefaultHandler,       /* UART6 */
    IntDefaultHandler,       /* UART7 */

    /* Additional vectors */
    0, 0, 0, 0,
    IntDefaultHandler,       /* I2C2 */
    IntDefaultHandler,       /* I2C3 */
    IntDefaultHandler,       /* Timer 4A */
    IntDefaultHandler,       /* Timer 4B */

    /* Reserved vectors */
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,

    /* Wide timers */
    IntDefaultHandler,       /* Timer 5A */
    IntDefaultHandler,       /* Timer 5B */
    IntDefaultHandler,       /* Wide Timer 0A */
    IntDefaultHandler,       /* Wide Timer 0B */
    IntDefaultHandler,       /* Wide Timer 1A */
    IntDefaultHandler,       /* Wide Timer 1B */
    IntDefaultHandler,       /* Wide Timer 2A */
    IntDefaultHandler,       /* Wide Timer 2B */
    IntDefaultHandler,       /* Wide Timer 3A */
    IntDefaultHandler,       /* Wide Timer 3B */
    IntDefaultHandler,       /* Wide Timer 4A */
    IntDefaultHandler,       /* Wide Timer 4B */
    IntDefaultHandler        /* Wide Timer 5A */
};

/******************************************************************************
 * Reset Handler
 ******************************************************************************/

void ResetISR(void)
{
    /*
     * Start the IAR C runtime.
     * Initializes data, zero-initializes BSS,
     * and eventually calls main().
     */
    __iar_program_start();
}

/******************************************************************************
 * Default Interrupt Handlers
 ******************************************************************************/

static void NmiSR(void)
{
    while (1)
    {
    }
}

static void FaultISR(void)
{
    while (1)
    {
    }
}

static void IntDefaultHandler(void)
{
    while (1)
    {
    }
}
