/*
 * config.h — Pin map and tuning constants
 * Project : Smart Home Automation & Security System (ATmega328P)
 * Author  : Asif Ahmed — CSE 331
 *
 * All hardware-dependent values live here so the firmware can be adapted to
 * different lab boards without touching the logic modules.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Pin map (Arduino Uno / ATmega328P)
// ---------------------------------------------------------------------------
static const uint8_t PIN_DHT          = 2;    // DHT11 data (4.7k pull-up to 5V)
static const uint8_t PIN_PIR          = 3;    // PIR OUT -> INT1 (external interrupt)
static const uint8_t PIN_LDR          = A0;   // LDR divider midpoint -> ADC0
static const uint8_t PIN_LIGHT_RELAY  = 4;    // Relay module IN (ACTIVE LOW)
static const uint8_t PIN_BUZZER       = 5;    // Active buzzer / piezo driver
static const uint8_t PIN_SERVO        = 6;    // Servo signal (Timer1 PWM)
static const uint8_t PIN_BTN_ARM      = 7;    // ARM / DISARM button (INPUT_PULLUP)
static const uint8_t PIN_BTN_DOOR     = 8;    // LOCK / UNLOCK button (INPUT_PULLUP)
static const uint8_t PIN_STATUS_LED   = 13;   // On-board status LED

// ---------------------------------------------------------------------------
// Relay logic (module is active-low: LOW energises coil / closes contact)
// ---------------------------------------------------------------------------
#define RELAY_ON_LEVEL   LOW
#define RELAY_OFF_LEVEL  HIGH

// ---------------------------------------------------------------------------
// Sensor / decision thresholds  (tune these for your room)
// ---------------------------------------------------------------------------
static const int   LDR_DARK_THRESHOLD   = 400;    // ADC 0..1023; dark if raw < 400
static const float TEMP_ALERT_C         = 40.0f;  // Fire / over-temperature limit
static const float HUMID_ALERT_PCT      = 80.0f;  // Optional humidity limit

// ---------------------------------------------------------------------------
// Timing constants (milliseconds) — all non-blocking
// ---------------------------------------------------------------------------
static const unsigned long SENSOR_PERIOD_MS   = 1000UL;  // DHT11 needs >= 1 s
static const unsigned long DISPLAY_PERIOD_MS  = 500UL;
static const unsigned long HEARTBEAT_MS       = 500UL;
static const unsigned long BTN_DEBOUNCE_MS    = 50UL;
static const unsigned long MOTION_LATCH_MS    = 15000UL; // security alert hold time
static const unsigned long MANUAL_OVERRIDE_MS = 30000UL; // manual relay timeout
static const unsigned long BUZZER_TEST_MS     = 300UL;

// ---------------------------------------------------------------------------
// Communication / display
// ---------------------------------------------------------------------------
static const unsigned long BAUD_RATE      = 9600UL;
static const uint8_t       LCD_ADDRESS    = 0x27;   // common PCF8574 address
static const uint8_t       LCD_COLS       = 16;
static const uint8_t       LCD_ROWS       = 2;

// ---------------------------------------------------------------------------
// Servo positions for the demonstration door lock
// ---------------------------------------------------------------------------
static const uint8_t SERVO_LOCKED_DEG   = 0;
static const uint8_t SERVO_UNLOCKED_DEG = 90;

#endif // CONFIG_H
