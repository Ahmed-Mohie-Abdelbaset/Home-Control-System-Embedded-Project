#include <stdint.h>
#include "dio.h"
#include "buzzer.h"

static uint8_t running = 0;
static uint8_t sounding = 0;
static uint32_t lastToggle = 0;

void Buzzer_Init(void)
{
    DIO_Init(BUZZER_PORT, BUZZER_PIN, OUTPUT);
    DIO_WritePin(BUZZER_PORT, BUZZER_PIN, LOW);

    running = 0;
    sounding = 0;
}

void Buzzer_Update(uint8_t alarmActive, uint32_t nowMs)
{
    if(!alarmActive)
    {
        if(running)
        {
            running = 0;
            sounding = 0;
            DIO_WritePin(BUZZER_PORT, BUZZER_PIN, LOW);
        }

        return;
    }

    if(!running)
    {
        running = 1;
        sounding = 1;
        lastToggle = nowMs;
        DIO_WritePin(BUZZER_PORT, BUZZER_PIN, HIGH);
        return;
    }

    if(sounding)
    {
        if((nowMs - lastToggle) >= BUZZER_ON_MS)
        {
            sounding = 0;
            lastToggle = nowMs;
            DIO_WritePin(BUZZER_PORT, BUZZER_PIN, LOW);
        }
    }
    else
    {
        if((nowMs - lastToggle) >= BUZZER_OFF_MS)
        {
            sounding = 1;
            lastToggle = nowMs;
            DIO_WritePin(BUZZER_PORT, BUZZER_PIN, HIGH);
        }
    }
}
