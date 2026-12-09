/*
 * actuators.cpp — Output drivers
 * Project : Smart Home Automation & Security System (ATmega328P)
 * Author  : Asif Ahmed — CSE 331
 *
 * Interfacing concepts demonstrated here:
 *   - Digital output driving an active-low relay module (with opto/flyback on module)
 *   - Timer1 PWM for servo position via the Servo library
 *   - tone()/noTone() buzzer alarm patterns (non-blocking)
 *   - Status LED digital output
 */
#include "actuators.h"
#include "config.h"

#include <Servo.h>

static Servo  doorServo;
static bool   s_lightOn   = false;
static bool   s_doorLocked = true;
static bool   s_buzzerOn  = false;

void actuators_init()
{
  // Relay module: active-low input. Start with the relay OFF (HIGH).
  pinMode(PIN_LIGHT_RELAY, OUTPUT);
  digitalWrite(PIN_LIGHT_RELAY, RELAY_OFF_LEVEL);
  s_lightOn = false;

  // Buzzer
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  s_buzzerOn = false;

  // Status LED
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, LOW);

  // Servo: attach signal pin (Timer1 PWM) and engage the lock.
  doorServo.attach(PIN_SERVO);
  doorServo.write(SERVO_LOCKED_DEG);
  s_doorLocked = true;
}

void actuators_light(bool on)
{
  if (on == s_lightOn) return;              // avoid unnecessary writes/chatter
  s_lightOn = on;
  digitalWrite(PIN_LIGHT_RELAY, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

bool actuators_lightState()
{
  return s_lightOn;
}

void actuators_door(bool locked)
{
  s_doorLocked = locked;
  doorServo.write(locked ? SERVO_LOCKED_DEG : SERVO_UNLOCKED_DEG);
}

bool actuators_doorLocked()
{
  return s_doorLocked;
}

void actuators_buzzerOn()
{
  if (!s_buzzerOn) {
    tone(PIN_BUZZER, 1200);                 // 1.2 kHz tone
    s_buzzerOn = true;
  }
}

void actuators_buzzerOff()
{
  if (s_buzzerOn) {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);
    s_buzzerOn = false;
  }
}

/*
 * Generate distinct alarm patterns without delay():
 *   Fire    : fast repeating 300 ms on / 300 ms off at 1.5 kHz
 *   Security: slower double-beep pattern at 900 Hz
 */
void actuators_alarmTick(bool fireAlert)
{
  const unsigned long period = fireAlert ? 600UL : 1000UL;
  const unsigned long phase  = millis() % period;
  bool shouldSound;

  if (fireAlert) {
    shouldSound = (phase < 300UL);
  } else {
    shouldSound = (phase < 150UL) || (phase >= 300UL && phase < 450UL);
  }

  if (shouldSound && !s_buzzerOn) {
    tone(PIN_BUZZER, fireAlert ? 1500 : 900);
    s_buzzerOn = true;
  } else if (!shouldSound && s_buzzerOn) {
    noTone(PIN_BUZZER);
    s_buzzerOn = false;
  }
}

void actuators_statusLed(bool on)
{
  digitalWrite(PIN_STATUS_LED, on ? HIGH : LOW);
}
