#ifndef BUZZER_H_
#define BUZZER_H_

#include <stdint.h>
#include "dio.h"

/* Active 5 V buzzer: PD2 -> 1k -> BD135 base, buzzer between +5 V and
   the collector (HIGH on PD2 = buzzer sounds). */
#define BUZZER_PORT PORTD
#define BUZZER_PIN  PIN2

#define BUZZER_ON_MS  500
#define BUZZER_OFF_MS 500

void Buzzer_Init(void);

/* Beeps (on / off) while alarmActive is 1, silent otherwise.
   Call it often from the main loop. */
void Buzzer_Update(uint8_t alarmActive, uint32_t nowMs);

#endif
