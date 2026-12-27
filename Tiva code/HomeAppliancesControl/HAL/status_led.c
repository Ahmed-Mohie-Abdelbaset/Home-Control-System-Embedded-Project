#include <stdint.h>
#include "dio.h"
#include "status_led.h"

static uint8_t connected = 0;
static uint8_t wasActive = 0;
static uint32_t activeSince = 0;

static void ShowState(uint8_t isConnected)
{
    DIO_WritePin(STATUS_WHITE_PORT, STATUS_WHITE_PIN,
                 isConnected ? HIGH : LOW);

    DIO_WritePin(STATUS_RED_PORT, STATUS_RED_PIN,
                 isConnected ? LOW : HIGH);
}

void StatusLed_Init(void)
{
    DIO_Init(BT_STATE_PORT, BT_STATE_PIN, INPUT);

    /* a floating pin must read as "not connected" */
#if (BT_STATE_CONNECTED_LEVEL == HIGH)
    DIO_SetPDR(BT_STATE_PORT, BT_STATE_PIN, ENABLE);
#else
    DIO_SetPUR(BT_STATE_PORT, BT_STATE_PIN, ENABLE);
#endif

    DIO_Init(STATUS_WHITE_PORT, STATUS_WHITE_PIN, OUTPUT);
    DIO_Init(STATUS_RED_PORT, STATUS_RED_PIN, OUTPUT);

    connected = 0;
    wasActive = 0;

    ShowState(0);
}

void StatusLed_Update(uint32_t nowMs)
{
    uint8_t active;
    uint8_t newState;

    active = (DIO_ReadPin(BT_STATE_PORT, BT_STATE_PIN) ==
              BT_STATE_CONNECTED_LEVEL) ? 1 : 0;

    if(active)
    {
        if(!wasActive)
        {
            wasActive = 1;
            activeSince = nowMs;
        }

        newState = ((nowMs - activeSince) >= BT_STATE_STABLE_MS) ? 1 : 0;
    }
    else
    {
        wasActive = 0;
        newState = 0;               /* drop to red immediately */
    }

    if(newState != connected)
    {
        connected = newState;
        ShowState(connected);
    }
}

uint8_t StatusLed_IsConnected(void)
{
    return connected;
}
