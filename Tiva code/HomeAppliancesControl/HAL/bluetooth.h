#ifndef BLUETOOTH_H_
#define BLUETOOTH_H_

#include <stdint.h>
#include "uart1.h"

#define BT_LINE_MAX 24

void BT_Init(void);
void BT_SendLine(const char *text);
uint8_t BT_ReadLine(char *out);

#endif