#include <stdint.h>
#include "display.h"
#include "oled.h"
#include "systick.h"
#include "app.h"
#include "relay.h"
#include "door.h"
#include "ldr.h"

#define DISPLAY_LINE_MAX    21
#define DISPLAY_REFRESH_MS  100
#define DISPLAY_RETRY_MS    3000

static char lineBuf[DISPLAY_LINE_MAX + 1];

static uint32_t lastDraw = 0;
static uint32_t lastRetry = 0;
static uint8_t retryStarted = 0;

static char *AppendText(char *p, const char *text)
{
    while(*text != '\0')
        *p++ = *text++;

    *p = '\0';

    return p;
}

static char *AppendInt(char *p, int16_t value)
{
    char temp[6];
    uint8_t n = 0;
    uint16_t mag;

    if(value < 0)
    {
        *p++ = '-';
        mag = (uint16_t)(-value);
    }
    else
    {
        mag = (uint16_t)value;
    }

    do
    {
        temp[n++] = (char)('0' + (mag % 10));
        mag /= 10;
    }
    while(mag > 0);

    while(n > 0)
        *p++ = temp[--n];

    *p = '\0';

    return p;
}

void Display_Update(
    uint16_t lightRaw,
    uint8_t btConnected)
{
    char temp[8];
    char *p;
    uint32_t now = Millis();

    if(!OLED_IsReady())
    {
        /* OLED missing at start-up or unplugged later: try again
         * every few seconds without disturbing anything else. */
        if(retryStarted && ((now - lastRetry) < DISPLAY_RETRY_MS))
            return;

        retryStarted = 1;
        lastRetry = now;

        if(!OLED_Init())
            return;
    }
    else if((now - lastDraw) < DISPLAY_REFRESH_MS)
    {
        return;
    }

    lastDraw = now;

    OLED_Clear();

    /* Row 0: title */
    OLED_DrawString(0, 0, "HOME APPLIANCES");

    /* Row 1: temperature and limit */
    App_FormatTenths(App_GetTemperature(), temp);
    p = lineBuf;
    p = AppendText(p, "TEMP:");
    p = AppendText(p, temp);
    p = AppendText(p, "C LIM:");
    p = AppendInt(p, App_GetLimit());
    p = AppendText(p, "C");
    OLED_DrawString(0, 1, lineBuf);

    /* Row 2: lamp and plug relays */
    p = lineBuf;
    p = AppendText(p, "LAMP:");
    p = AppendText(p,
        Relay_Get(RELAY_LAMP) ? "ON" : "OFF");
    p = AppendText(p, " PLUG:");
    p = AppendText(p,
        Relay_Get(RELAY_PLUG) ? "ON" : "OFF");
    OLED_DrawString(0, 2, lineBuf);

    /* Row 3: door */
    p = lineBuf;
    p = AppendText(p, "DOOR:");
    p = AppendText(p,
        (Door_GetState() == DOOR_OPEN) ? "OPEN" : "CLOSED");
    OLED_DrawString(0, 3, lineBuf);

    /* Row 4: light sensor */
    p = lineBuf;
    p = AppendText(p, "LIGHT:");
    p = AppendText(p,
        LDR_IsDark(lightRaw) ? "DARK" : "BRIGHT");
    p = AppendText(p, " ");
    p = AppendInt(p, LDR_BrightnessPercent(lightRaw));
    p = AppendText(p, "%");
    OLED_DrawString(0, 4, lineBuf);

    /* Row 5: Bluetooth link */
    p = lineBuf;
    p = AppendText(p, "BT:");
    p = AppendText(p,
        btConnected ? "CONNECTED" : "DISCONNECTED");
    OLED_DrawString(0, 5, lineBuf);

    /* Row 6: alarm state */
    p = lineBuf;
    p = AppendText(p, "ALARM:");
    p = AppendText(p,
        App_GetAlarm() ? "ON" : "OFF");
    OLED_DrawString(0, 6, lineBuf);

    /* Row 7: raw LDR value for threshold calibration */
    p = lineBuf;
    p = AppendText(p, "LDR RAW:");
    p = AppendInt(p, (int16_t)lightRaw);
    OLED_DrawString(0, 7, lineBuf);

    OLED_Flush();

    /* A failed transfer switches the OLED off: start the retry timer now,
     * so the next attempt comes in 3 s and not immediately. */
    if(!OLED_IsReady())
    {
        retryStarted = 1;
        lastRetry = now;
    }
}
