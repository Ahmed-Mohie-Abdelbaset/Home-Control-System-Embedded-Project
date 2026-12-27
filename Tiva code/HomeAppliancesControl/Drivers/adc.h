#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>

#define ADC_MODULE_0 0
#define ADC_MODULE_1 1

#define ADC_SS0 0
#define ADC_SS1 1
#define ADC_SS2 2
#define ADC_SS3 3

#define ADC_CHANNEL_0  0
#define ADC_CHANNEL_1  1
#define ADC_CHANNEL_2  2
#define ADC_CHANNEL_3  3
#define ADC_CHANNEL_4  4
#define ADC_CHANNEL_5  5
#define ADC_CHANNEL_6  6
#define ADC_CHANNEL_7  7
#define ADC_CHANNEL_8  8
#define ADC_CHANNEL_9  9
#define ADC_CHANNEL_10 10
#define ADC_CHANNEL_11 11

#define ADC_MAX_VALUE 4095

/* Second analog input (bonus LDR): PE2 = AIN1 on ADC0 sample sequencer 2.
   Independent from the LM35 reading, which stays on sequencer 3. */
#define ADC_PE2_CHANNEL 1

void ADC_Init(uint8_t channel);
void ADC_InitPE2(void);
uint16_t ADC_ReadPE2(void);
uint16_t ADC_Read(void);
uint32_t ADC_ToMillivolts(uint16_t adcValue);

#endif