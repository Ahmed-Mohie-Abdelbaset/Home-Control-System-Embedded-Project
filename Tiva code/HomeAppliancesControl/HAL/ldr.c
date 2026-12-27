#include <stdint.h>
#include "adc.h"
#include "ldr.h"

static uint8_t dark = 0;

void LDR_Init(void)
{
    ADC_InitPE2();
}

uint16_t LDR_ReadRaw(void)
{
    uint32_t sum = 0;
    uint8_t i;

    for(i = 0; i < LDR_SAMPLES; i++)
    {
        sum += ADC_ReadPE2();
    }

    return (uint16_t)(sum / LDR_SAMPLES);
}

uint8_t LDR_BrightnessPercent(uint16_t raw)
{
    uint32_t percent;

    if(raw > ADC_MAX_VALUE)
        raw = ADC_MAX_VALUE;

    percent = ((uint32_t)raw * 100UL) / ADC_MAX_VALUE;

#if LDR_INVERT
    percent = 100UL - percent;
#endif

    return (uint8_t)percent;
}

uint8_t LDR_IsDark(uint16_t raw)
{
    uint8_t percent = LDR_BrightnessPercent(raw);

    if(percent < LDR_DARK_BELOW_PERCENT)
        dark = 1;
    else if(percent > LDR_BRIGHT_ABOVE_PERCENT)
        dark = 0;

    return dark;
}
