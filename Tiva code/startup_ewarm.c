
/******************************************************************************
 * File: startup_ewarm.c
 * Project: Home Appliances Control
 * Board: TM4C123GH6PM Tiva C LaunchPad
 * IDE: IAR Embedded Workbench for Arm
 *
 * Description:
 * Startup file containing:
 *  - Initial stack pointer
 *  - Reset handler
 *  - Interrupt vector table
 *  - SysTick interrupt handler
 *  - GPIO Port A interrupt handler
 *  - UART1 interrupt handler
 ******************************************************************************/

#include <stdint.h>

#pragma language=extended

/******************************************************************************
 * External functions
 ******************************************************************************/

extern void __iar_program_start(void);

extern void SystickHandler(void);
extern void GPIOPortA_Handler(void);
extern void UART1_Handler(void);

/******************************************************************************
 * Function declarations
 ******************************************************************************/

void ResetISR(void);

static void NmiSR(void);
static void FaultISR(void);
static void IntDefaultHandler(void);

/******************************************************************************
 * Stack allocation
 ******************************************************************************/

static uint32_t pui32Stack[128] @ ".noinit";

/******************************************************************************
 * Vector table entry definition
 ******************************************************************************/

typedef union
{
    void (*pfnHandler)(void);
    uint32_t ui32Ptr;
} uVectorEntry;

/******************************************************************************
 * Interrupt Vector Table
 *
 * Exception numbers:
 * 0  = Initial stack pointer
 * 1  = Reset
 * 2  = NMI
 * 3  = Hard Fault
 * 11 = SVCall
 * 14 = PendSV
 * 15 = SysTick
 *
 * External interrupts:
 * 0  = GPIO Port A
 * 6  = UART1
 ******************************************************************************/

__root const uVectorEntry __vector_table[] @ ".intvec" =
{
    /* Cortex-M4 core vectors */

    { .ui32Ptr = (uint32_t)pui32Stack + sizeof(pui32Stack) },

    ResetISR,
    NmiSR,
    FaultISR,
    IntDefaultHandler,       /* MPU Fault */
    IntDefaultHandler,       /* Bus Fault */
    IntDefaultHandler,       /* Usage Fault */

    0,
    0,
    0,
    0,

    IntDefaultHandler,       /* SVCall */
    IntDefaultHandler,       /* Debug Monitor */

    0,

    IntDefaultHandler,       /* PendSV */
    SystickHandler,          /* SysTick */

    /* External interrupt vectors */

    GPIOPortA_Handler,      /* IRQ 0: GPIO Port A */
    IntDefaultHandler,      /* IRQ 1: GPIO Port B */
    IntDefaultHandler,      /* IRQ 2: GPIO Port C */
    IntDefaultHandler,      /* IRQ 3: GPIO Port D */
    IntDefaultHandler,      /* IRQ 4: GPIO Port E */
    IntDefaultHandler,      /* IRQ 5: UART0 */
    UART1_Handler           /* IRQ 6: UART1 */
};

/******************************************************************************
 * Reset Handler
 *
 * Transfers control to the IAR C runtime initialization.
 * The runtime initializes memory and calls main().
 ******************************************************************************/

void ResetISR(void)
{
    __iar_program_start();
}

/******************************************************************************
 * NMI Handler
 ******************************************************************************/

static void NmiSR(void)
{
    while(1)
    {
    }
}

/******************************************************************************
 * Fault Handler
 ******************************************************************************/

static void FaultISR(void)
{
    while(1)
    {
    }
}

/******************************************************************************
 * Default Interrupt Handler
 ******************************************************************************/

static void IntDefaultHandler(void)
{
    while(1)
    {
    }
}
