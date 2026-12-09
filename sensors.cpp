/*
 * sensors.cpp — Sensor drivers
 * Project : Smart Home Automation & Security System (ATmega328P)
 * Author  : Asif Ahmed — CSE 331
 *
 * Interfacing concepts demonstrated here:
 *   - Single-wire digital sensor protocol (DHT11) via Adafruit DHT library
 *   - External hardware interrupt INT1 (PIR rising edge)
 *   - 10-bit ADC analog acquisition (LDR voltage divider on ADC0)
 */
#include "sensors.h"
#include "config.h"

#include <DHT.h>

// DHT11 object: data pin D2, sensor type DHT11.
static DHT dht(PIN_DHT, DHT11);

// Flag set by the PIR interrupt service routine. Must be volatile because it
// is modified asynchronously by hardware interrupt context.
static volatile bool s_motionFlag = false;

/*
 * Interrupt Service Routine for the PIR sensor.
 * Keep ISRs as short as possible: set a flag and return. All decision logic
 * is performed later in the main loop.
 */
static void pirIsr()
{
  s_motionFlag = true;
}

void sensors_init()
{
  // PIR output is a digital input; INT1 triggers on RISING edge.
  pinMode(PIN_PIR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_PIR), pirIsr, RISING);

  // A0 is an analog input by default; no pinMode needed for ADC.
  dht.begin();
}

bool sensors_consumeMotion()
{
  // Disable interrupts briefly so the flag cannot change between test and clear.
  noInterrupts();
  bool pending = s_motionFlag;
  s_motionFlag = false;
  interrupts();
  return pending;
}

SensorData sensors_read()
{
  SensorData d;
  d.timestampMs = millis();

  // --- DHT11: temperature & humidity -------------------------------------
  d.humidity    = dht.readHumidity();
  d.temperature = dht.readTemperature();   // Celsius by default
  // NaN check without math.h: a NaN never equals itself. This also avoids
  // AVR-libc / Arduino macro conflicts with isnan().
  d.dhtValid    = (d.humidity == d.humidity) && (d.temperature == d.temperature);

  if (!d.dhtValid) {
    d.humidity    = 0.0f;
    d.temperature = 0.0f;
  }

  // --- LDR: 10-bit ADC reading -------------------------------------------
  d.lightRaw  = analogRead(PIN_LDR);          // 0..1023
  d.lightDark = (d.lightRaw < LDR_DARK_THRESHOLD);

  // --- PIR: consume any motion edge captured by the ISR -------------------
  d.motion = sensors_consumeMotion();

  return d;
}
