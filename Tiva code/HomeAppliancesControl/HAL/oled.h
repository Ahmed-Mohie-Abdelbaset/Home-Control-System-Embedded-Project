#ifndef OLED_H_
#define OLED_H_

#include <stdint.h>

#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_PAGES   (OLED_HEIGHT / 8)

/* SSD1306 0.96" OLED on I2C1 (PA6 = SCL, PA7 = SDA) */
#define OLED_I2C_ADDR 0x3C      /* 0x3D on some boards */

/* Returns 1 if the panel responded, 0 if it is missing or failed. */
uint8_t OLED_Init(void);

/* 1 while the panel is initialised and answering. It becomes 0 if a
 * transfer fails (for example the display is unplugged); call
 * OLED_Init() again to bring it back. */
uint8_t OLED_IsReady(void);

/* Clears the RAM framebuffer (not the screen until OLED_Flush). */
void OLED_Clear(void);

/* Draw a string at column x (pixels, multiple of 6) in page 0..7.
 * Lowercase letters are shown as capitals. */
void OLED_DrawString(
    uint8_t x,
    uint8_t page,
    const char *text);

/* Push the RAM framebuffer to the display. Only the pages (8 pixel
 * rows) that changed since the last flush are sent. */
void OLED_Flush(void);

#endif
