
/******************************************************************************
 * File: main.c
 * Project: Home Appliances Control
 * Board: TM4C123GH6PM
 ******************************************************************************/

#include <stdint.h>
#include "tm4c123gh6pm.h"

#include "app.h"
#include "relay.h"
#include "door.h"
#include "lm35.h"
#include "bluetooth.h"
#include "systick.h"

/* Bonus hardware */
#include "ldr.h"
#include "buzzer.h"
#include "status_led.h"
#include "oled.h"
#include "display.h"

int main(void)
{
    char line[BT_LINE_MAX];
    uint16_t lightRaw = 0;
    uint32_t now;

    /* Initialize hardware drivers */
    SysTick_Init();
    Relay_Init();
    Door_Init();
    LM35_Init();
    BT_Init();

    /* Enable global interrupts */
    __asm("CPSIE I");

    /* Initialize application */
    App_Init(Door_GetState());

    /* Send initial door state */
    App_OnDoorChange(Door_GetState());

    /* Initialize bonus hardware (the core above works without any of it) */
    LDR_Init();
    Buzzer_Init();
    StatusLed_Init();
    (void)OLED_Init();      /* no display attached: Display_Update retries */

    while (1)
    {
        now = Millis();

        /* Receive Bluetooth commands */
        if (BT_ReadLine(line))
        {
            App_HandleLine(line);
        }

        /* Check door status */
        if (Door_Update(Millis()))
        {
            App_OnDoorChange(Door_GetState());
        }

        /* Read temperature (and light) every second */
        if (SysTick_SecondElapsed())
        {
            App_OnTemperature(LM35_ReadTenths());
            lightRaw = LDR_ReadRaw();
        }

        /* Bonus: connection LEDs, alarm buzzer and OLED screen */
        StatusLed_Update(now);
        Buzzer_Update(App_GetAlarm(), now);
        Display_Update(lightRaw, StatusLed_IsConnected());

        /* Wait for interrupt */
        __asm("WFI");
    }
}
