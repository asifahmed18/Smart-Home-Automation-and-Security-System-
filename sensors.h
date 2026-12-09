/*
 * sensors.h — Sensor module interface
 * Author: Asif Ahmed — CSE 331
 *
 * Demonstrates: single-wire digital sensor (DHT11), external interrupt (PIR),
 * and 10-bit ADC acquisition (LDR).
 */
#ifndef SENSORS_H
#define SENSORS_H

#include "types.h"

// Initialise DHT11 library, PIR pin + INT1 interrupt, and ADC pin.
void sensors_init();

// Read all sensors and return a consolidated snapshot. Call no faster than
// once per second (DHT11 limitation).
SensorData sensors_read();

// Return true if a PIR rising edge was recorded, and clear the flag.
// Atomic read-and-clear avoids race conditions with the ISR.
bool sensors_consumeMotion();

#endif // SENSORS_H
