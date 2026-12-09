#ifndef BMS_H
#define BMS_H

#include <Arduino.h>

#define BMS_LEN_RESPONSE 128

// Saihang / Anenji 12.8 V LiFePO4 BMS over UART1 (GPIO5 RX, GPIO6 TX).
void setupBms();
void loopBms(uint32_t now);

#endif
