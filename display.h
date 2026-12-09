/*
 * display.h — 16x2 I2C LCD interface
 * Author: Asif Ahmed — CSE 331
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include "types.h"

void display_init();
void display_clear();

// Render a full status frame. Float values are formatted manually because
// avr-libc's printf/sprintf does not support %f on AVR.
void display_status(const SensorData& d,
                    SystemMode mode,
                    bool lightOn,
                    bool locked,
                    bool fireAlert,
                    bool securityAlert);

#endif // DISPLAY_H
