/*
 * actuators.h — Output driver module interface
 * Author: Asif Ahmed — CSE 331
 *
 * Demonstrates: digital GPIO (relay, LED), timer PWM (servo), and tone/buzzer.
 */
#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>

void actuators_init();

// Lighting relay (active-low module; 'on' energises the coil).
void actuators_light(bool on);
bool actuators_lightState();

// Servo door lock: true = locked (0 deg), false = unlocked (90 deg).
void actuators_door(bool locked);
bool actuators_doorLocked();

// Buzzer control and a non-blocking alert tone pattern.
void actuators_buzzerOn();
void actuators_buzzerOff();
void actuators_alarmTick(bool fireAlert);   // call every loop while alarm active

// Status LED.
void actuators_statusLed(bool on);

#endif // ACTUATORS_H
