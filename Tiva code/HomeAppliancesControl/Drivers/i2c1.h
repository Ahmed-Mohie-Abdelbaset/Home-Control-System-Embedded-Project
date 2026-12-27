#ifndef I2C1_H_
#define I2C1_H_

#include <stdint.h>

/* Bus speed with a 16 MHz system clock: TPR = 16 MHz / (20 * speed) - 1
 *   100 kHz -> 7   (default, safe on a breadboard)
 *   400 kHz -> 1 */
#define I2C1_TPR 7

/* I2C1 master on PA6 (SCL) and PA7 (SDA) */
void I2C1_Init(void);

/* Write a block of bytes to a 7-bit slave address.
 * Returns 1 on success, 0 on NACK, bus error or timeout.
 * Never blocks forever. */
uint8_t I2C1_Write(
    uint8_t slaveAddr,
    const uint8_t *data,
    uint16_t length);

#endif
