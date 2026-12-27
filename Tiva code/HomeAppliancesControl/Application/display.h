#ifndef DISPLAY_H_
#define DISPLAY_H_

#include <stdint.h>

/* Redraw the OLED status dashboard from the current system state.
 *
 * Safe to call as often as you like (every main-loop pass is fine):
 *  - it redraws at most every 100 ms,
 *  - only the screen lines that changed are sent to the display,
 *  - if the OLED is missing or gets unplugged it retries every 3 s
 *    and does nothing in between, so the rest of the system is
 *    never slowed down.
 *
 * lightRaw: 12-bit LDR reading (0..4095) from LDR_ReadRaw().
 */
void Display_Update(
    uint16_t lightRaw,
    uint8_t btConnected);

#endif
