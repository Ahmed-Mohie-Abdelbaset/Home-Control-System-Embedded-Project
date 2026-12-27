#include <stdint.h>
#include "i2c1.h"
#include "oled.h"

/* 5x7 font, ASCII 32..90 (lowercase is mapped to uppercase).
 * Each glyph is 5 columns, bit 0 is the top row. */
static const uint8_t font5x7[][5] =
{
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* ' ' */
    { 0x00, 0x00, 0x5F, 0x00, 0x00 }, /* '!' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '"' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '#' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '$' */
    { 0x43, 0x33, 0x08, 0x66, 0x61 }, /* '%' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '&' */
    { 0x00, 0x04, 0x03, 0x00, 0x00 }, /* '\'' */
    { 0x00, 0x1C, 0x22, 0x41, 0x00 }, /* '(' */
    { 0x00, 0x41, 0x22, 0x1C, 0x00 }, /* ')' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '*' */
    { 0x08, 0x08, 0x3E, 0x08, 0x08 }, /* '+' */
    { 0x00, 0x40, 0x20, 0x00, 0x00 }, /* ',' */
    { 0x08, 0x08, 0x08, 0x08, 0x08 }, /* '-' */
    { 0x00, 0x00, 0x60, 0x60, 0x00 }, /* '.' */
    { 0x40, 0x30, 0x08, 0x06, 0x01 }, /* '/' */
    { 0x3E, 0x51, 0x49, 0x45, 0x3E }, /* '0' */
    { 0x00, 0x42, 0x7F, 0x40, 0x00 }, /* '1' */
    { 0x42, 0x61, 0x51, 0x49, 0x46 }, /* '2' */
    { 0x21, 0x41, 0x45, 0x4B, 0x31 }, /* '3' */
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, /* '4' */
    { 0x27, 0x45, 0x45, 0x45, 0x39 }, /* '5' */
    { 0x3C, 0x4A, 0x49, 0x49, 0x30 }, /* '6' */
    { 0x01, 0x71, 0x09, 0x05, 0x03 }, /* '7' */
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, /* '8' */
    { 0x06, 0x49, 0x49, 0x29, 0x1E }, /* '9' */
    { 0x00, 0x00, 0x36, 0x00, 0x00 }, /* ':' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* ';' */
    { 0x08, 0x14, 0x22, 0x41, 0x00 }, /* '<' */
    { 0x14, 0x14, 0x14, 0x14, 0x14 }, /* '=' */
    { 0x00, 0x41, 0x22, 0x14, 0x08 }, /* '>' */
    { 0x02, 0x01, 0x51, 0x09, 0x06 }, /* '?' */
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, /* '@' */
    { 0x7E, 0x09, 0x09, 0x09, 0x7E }, /* 'A' */
    { 0x7F, 0x49, 0x49, 0x49, 0x36 }, /* 'B' */
    { 0x3E, 0x41, 0x41, 0x41, 0x22 }, /* 'C' */
    { 0x7F, 0x41, 0x41, 0x22, 0x1C }, /* 'D' */
    { 0x7F, 0x49, 0x49, 0x49, 0x41 }, /* 'E' */
    { 0x7F, 0x09, 0x09, 0x09, 0x01 }, /* 'F' */
    { 0x3E, 0x41, 0x49, 0x49, 0x3A }, /* 'G' */
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, /* 'H' */
    { 0x00, 0x41, 0x7F, 0x41, 0x00 }, /* 'I' */
    { 0x20, 0x40, 0x41, 0x3F, 0x01 }, /* 'J' */
    { 0x7F, 0x08, 0x14, 0x22, 0x41 }, /* 'K' */
    { 0x7F, 0x40, 0x40, 0x40, 0x40 }, /* 'L' */
    { 0x7F, 0x02, 0x0C, 0x02, 0x7F }, /* 'M' */
    { 0x7F, 0x02, 0x04, 0x08, 0x7F }, /* 'N' */
    { 0x3E, 0x41, 0x41, 0x41, 0x3E }, /* 'O' */
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, /* 'P' */
    { 0x3E, 0x41, 0x51, 0x21, 0x5E }, /* 'Q' */
    { 0x7F, 0x09, 0x19, 0x29, 0x46 }, /* 'R' */
    { 0x46, 0x49, 0x49, 0x49, 0x31 }, /* 'S' */
    { 0x01, 0x01, 0x7F, 0x01, 0x01 }, /* 'T' */
    { 0x3F, 0x40, 0x40, 0x40, 0x3F }, /* 'U' */
    { 0x1F, 0x20, 0x40, 0x20, 0x1F }, /* 'V' */
    { 0x7F, 0x20, 0x18, 0x20, 0x7F }, /* 'W' */
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, /* 'X' */
    { 0x03, 0x04, 0x78, 0x04, 0x03 }, /* 'Y' */
    { 0x61, 0x51, 0x49, 0x45, 0x43 }  /* 'Z' */
};

#define FONT_FIRST 32
#define FONT_LAST  90

/* RAM copy of the picture, and a copy of what the screen currently shows.
 * Only the pages that differ are sent, so a normal update (one changing
 * value) costs about 12 ms instead of about 90 ms for the whole frame. */
static uint8_t frame[OLED_WIDTH * OLED_PAGES];
static uint8_t shadow[OLED_WIDTH * OLED_PAGES];
static uint8_t pageBuf[1 + OLED_WIDTH];   /* data control byte + one page */

static uint8_t oledReady = 0;
static uint8_t pageKnown = 0;   /* bit n = shadow page n matches the screen */

static const uint8_t initSequence[] =
{
    0x00,                   /* control: command stream */
    0xAE,                   /* display off */
    0xD5, 0x80,             /* clock divide */
    0xA8, 0x3F,             /* multiplex 1/64 */
    0xD3, 0x00,             /* display offset 0 */
    0x40,                   /* start line 0 */
    0x8D, 0x14,             /* charge pump on */
    0x20, 0x00,             /* horizontal addressing */
    0xA1,                   /* segment remap */
    0xC8,                   /* COM scan reversed */
    0xDA, 0x12,             /* COM pins */
    0x81, 0xCF,             /* contrast */
    0xD9, 0xF1,             /* pre-charge */
    0xDB, 0x40,             /* VCOMH */
    0xA4,                   /* resume from RAM */
    0xA6,                   /* normal (not inverted) */
    0x2E,                   /* scrolling off */
    0xAF                    /* display on */
};

/* Sends one page (128 columns) of 'frame' to the display. */
static uint8_t SendPage(uint8_t page)
{
    uint8_t window[7];
    uint16_t base = (uint16_t)page * OLED_WIDTH;
    uint8_t i;

    window[0] = 0x00;                       /* control: command stream */
    window[1] = 0x21;                       /* column address */
    window[2] = 0;
    window[3] = OLED_WIDTH - 1;
    window[4] = 0x22;                       /* page address */
    window[5] = page;
    window[6] = page;

    if(!I2C1_Write(OLED_I2C_ADDR, window, sizeof(window)))
        return 0;

    pageBuf[0] = 0x40;                      /* control: GDDRAM data */

    for(i = 0; i < OLED_WIDTH; i++)
        pageBuf[1 + i] = frame[base + i];

    return I2C1_Write(OLED_I2C_ADDR, pageBuf, sizeof(pageBuf));
}

uint8_t OLED_Init(void)
{
    I2C1_Init();

    oledReady = 0;
    pageKnown = 0;      /* the screen content is unknown: send every page */

    if(!I2C1_Write(OLED_I2C_ADDR, initSequence, sizeof(initSequence)))
        return 0;

    oledReady = 1;
    OLED_Clear();
    OLED_Flush();       /* clears oledReady again if the panel stops answering */

    return oledReady;
}

uint8_t OLED_IsReady(void)
{
    return oledReady;
}

void OLED_Clear(void)
{
    uint16_t i;

    for(i = 0; i < (OLED_WIDTH * OLED_PAGES); i++)
        frame[i] = 0x00;
}

void OLED_DrawString(
    uint8_t x,
    uint8_t page,
    const char *text)
{
    uint8_t ch;
    const uint8_t *glyph;
    uint8_t col;
    uint16_t base;

    if(page >= OLED_PAGES)
        return;

    while(*text != '\0' && x <= (OLED_WIDTH - 6))
    {
        ch = (uint8_t)*text++;

        if(ch >= 'a' && ch <= 'z')
            ch = (uint8_t)(ch - ('a' - 'A'));

        if(ch < FONT_FIRST || ch > FONT_LAST)
            ch = '?';

        glyph = font5x7[ch - FONT_FIRST];
        base = (uint16_t)page * OLED_WIDTH + x;

        for(col = 0; col < 5; col++)
            frame[base + col] = glyph[col];

        frame[base + 5] = 0x00;   /* spacing column */

        x = (uint8_t)(x + 6);
    }
}

void OLED_Flush(void)
{
    uint8_t page;
    uint16_t base;
    uint16_t i;
    uint8_t changed;

    if(!oledReady)
        return;

    for(page = 0; page < OLED_PAGES; page++)
    {
        base = (uint16_t)page * OLED_WIDTH;
        changed = ((pageKnown & (1U << page)) == 0U) ? 1U : 0U;

        for(i = 0; (i < OLED_WIDTH) && (changed == 0U); i++)
        {
            if(frame[base + i] != shadow[base + i])
                changed = 1U;
        }

        if(changed == 0U)
            continue;

        if(!SendPage(page))
        {
            /* The panel stopped answering: Display_Update will retry
             * OLED_Init() until it is back. */
            oledReady = 0;
            pageKnown = 0;
            return;
        }

        for(i = 0; i < OLED_WIDTH; i++)
            shadow[base + i] = frame[base + i];

        pageKnown |= (uint8_t)(1U << page);
    }
}
