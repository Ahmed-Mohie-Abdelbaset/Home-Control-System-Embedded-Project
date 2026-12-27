#ifndef LDR_H_
#define LDR_H_

#include <stdint.h>

/* LDR module: AO -> PE2 (VCC to the LaunchPad 3V3 pin, never 5 V) */
#define LDR_SAMPLES 16

/* 0: higher AO voltage means brighter room.
 * 1: higher AO voltage means darker room (some modules are like this).
 * If the brightness % on the display goes DOWN when you shine a torch
 * on the sensor, change this to 1. */
#define LDR_INVERT 0

/* "Dark" below 30 %, "Bright" again above 40 % (the gap avoids flicker) */
#define LDR_DARK_BELOW_PERCENT   30
#define LDR_BRIGHT_ABOVE_PERCENT 40

void LDR_Init(void);

/* Averaged 12-bit reading, 0..4095 (raw ADC value of PE2) */
uint16_t LDR_ReadRaw(void);

/* 0 = dark, 100 = bright */
uint8_t LDR_BrightnessPercent(uint16_t raw);

/* 1 while the room is dark. Has hysteresis, so call it with every
 * new reading (Display_Update does this). */
uint8_t LDR_IsDark(uint16_t raw);

#endif
