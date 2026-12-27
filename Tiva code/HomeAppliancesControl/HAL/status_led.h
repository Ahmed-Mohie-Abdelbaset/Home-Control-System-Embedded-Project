#ifndef STATUS_LED_H_
#define STATUS_LED_H_

#include <stdint.h>
#include "dio.h"

/* White LED: PC4 -> 1k -> BD135 base, LED switched by the transistor
   (HIGH = LED on).  Red LED: PC5 -> 330 ohm -> LED -> GND (HIGH = on). */
#define STATUS_WHITE_PORT PORTC
#define STATUS_WHITE_PIN  PIN4
#define STATUS_RED_PORT   PORTC
#define STATUS_RED_PIN    PIN5

/* HC-05 STATE pin -> PA5 */
#define BT_STATE_PORT PORTA
#define BT_STATE_PIN  PIN5

/* Level of the STATE pin while a phone is connected (HC-05: HIGH) */
#define BT_STATE_CONNECTED_LEVEL HIGH

/* The pin must stay in the "connected" level this long before the
   white LED turns on. This ignores the blinking STATE pin of modules
   that blink while waiting for a connection. */
#define BT_STATE_STABLE_MS 600

void StatusLed_Init(void);
void StatusLed_Update(uint32_t nowMs);

/* 1 = phone connected (white LED), 0 = not connected (red LED) */
uint8_t StatusLed_IsConnected(void);

#endif
