#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "i2c1.h"

#define I2C1_PINS_MASK      0xC0U   /* PA6 + PA7 */
#define I2C1_SDA_MASK       0x80U
#define I2C1_PCTL_MASK      0xFF000000U

/* PA6 = I2C1SCL and PA7 = I2C1SDA are port-mux function 3
 * (function 5 would be PWM, 6 does not exist on these pins). */
#define I2C1_PCTL_I2C       0x33000000U

#define I2C1_BUSY_TIMEOUT   5000U
#define I2C1_START_TIMEOUT  100U

/* Reset the master block after a timeout so it cannot stay stuck. */
static void Recover(void)
{
    I2C1_MCR_R = 0x00;
    I2C1_MCR_R = 0x10;
    I2C1_MTPR_R = I2C1_TPR;
}

void I2C1_Init(void)
{
    volatile uint32_t delay;
    uint32_t timeout = 100000U;

    /* Use the dedicated I2C run-mode clock-gating register.
     * Touching I2C1 while it is unclocked raises a bus fault. */
    SYSCTL_RCGCI2C_R |= SYSCTL_RCGCI2C_R1;   /* I2C1 clock */
    delay = SYSCTL_RCGCI2C_R;
    (void)delay;

    SYSCTL_RCGCGPIO_R |= 0x01;               /* Port A clock */
    delay = SYSCTL_RCGCGPIO_R;
    (void)delay;

    /* Wait until both clocks are ready. If they never come up, leave
     * the module untouched so the rest of the firmware keeps running. */
    while(((SYSCTL_PRI2C_R & SYSCTL_PRI2C_R1) == 0U) ||
          ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0U))
    {
        if(--timeout == 0U)
            return;
    }

    GPIO_PORTA_AMSEL_R &= ~I2C1_PINS_MASK;
    GPIO_PORTA_AFSEL_R |= I2C1_PINS_MASK;
    GPIO_PORTA_PCTL_R =
        (GPIO_PORTA_PCTL_R & ~I2C1_PCTL_MASK) | I2C1_PCTL_I2C;
    GPIO_PORTA_ODR_R |= I2C1_SDA_MASK;       /* SDA is open drain */
    GPIO_PORTA_PUR_R |= I2C1_PINS_MASK;      /* weak internal pull-ups */
    GPIO_PORTA_DEN_R |= I2C1_PINS_MASK;

    I2C1_MCR_R = 0x10;                       /* master function enable */
    I2C1_MTPR_R = I2C1_TPR;
}

static uint8_t WaitNotBusy(void)
{
    uint32_t timeout = I2C1_BUSY_TIMEOUT;

    while((I2C1_MCS_R & I2C_MCS_BUSY) != 0)
    {
        if(--timeout == 0U)
            return 0;
    }

    return 1;
}

static void StartCommand(uint8_t mcs)
{
    uint32_t timeout = I2C1_START_TIMEOUT;

    I2C1_MCS_R = mcs;

    while((I2C1_MCS_R & I2C_MCS_BUSY) == 0)
    {
        if(--timeout == 0U)
            return;
    }
}

uint8_t I2C1_Write(
    uint8_t slaveAddr,
    const uint8_t *data,
    uint16_t length)
{
    uint16_t i;
    uint8_t mcs;
    uint32_t status;
    uint32_t timeout;

    if(length == 0)
        return 1;

    /* Refuse to touch I2C1 registers unless its clock is running. */
    if((SYSCTL_PRI2C_R & SYSCTL_PRI2C_R1) == 0U)
        return 0;

    /* The bus must be idle before a new transfer starts. */
    timeout = I2C1_BUSY_TIMEOUT;

    while((I2C1_MCS_R & (I2C_MCS_BUSY | I2C_MCS_BUSBSY)) != 0)
    {
        if(--timeout == 0U)
        {
            Recover();
            return 0;
        }
    }

    I2C1_MSA_R = (uint32_t)slaveAddr << 1;   /* R/S = 0 (write) */

    for(i = 0; i < length; i++)
    {
        I2C1_MDR_R = data[i];

        if(length == 1)
            mcs = I2C_MCS_STOP | I2C_MCS_START | I2C_MCS_RUN;
        else if(i == 0)
            mcs = I2C_MCS_START | I2C_MCS_RUN;
        else if(i == (uint16_t)(length - 1))
            mcs = I2C_MCS_STOP | I2C_MCS_RUN;
        else
            mcs = I2C_MCS_RUN;

        StartCommand(mcs);

        if(!WaitNotBusy())
        {
            Recover();
            return 0;
        }

        status = I2C1_MCS_R;

        if((status & (I2C_MCS_ERROR | I2C_MCS_ARBLST)) != 0U)
        {
            /* NACK: release the bus, unless this command already
             * carried a STOP or the bus was lost to another master. */
            if(((status & I2C_MCS_ARBLST) == 0U) &&
               ((mcs & I2C_MCS_STOP) == 0U))
            {
                StartCommand(I2C_MCS_STOP);
                (void)WaitNotBusy();
            }

            return 0;
        }
    }

    return 1;
}
