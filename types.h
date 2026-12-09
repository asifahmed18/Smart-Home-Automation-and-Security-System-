/*
 * types.h — Shared data types used by all modules
 * Author: Asif Ahmed — CSE 331
 */
#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

// Operating modes of the controller.
// ALERT is a temporary overlay; g_armed (in the main sketch) remembers whether
// the system should return to AWAY or HOME when the alert clears.
enum SystemMode : uint8_t {
  MODE_HOME  = 0,   // Normal occupied mode
  MODE_AWAY  = 1,   // Armed: motion raises an alarm
  MODE_ALERT = 2    // Fire or intrusion alert active
};

// Snapshot of all sensor readings, produced by sensors_read().
struct SensorData {
  float    temperature;  // degrees Celsius
  float    humidity;     // percent RH
  int      lightRaw;     // ADC counts 0..1023
  bool     lightDark;    // true when ambient light is below threshold
  bool     motion;       // true if a PIR edge was consumed since last read
  bool     dhtValid;     // false if the DHT11 read failed (NaN)
  uint32_t timestampMs;  // millis() when the sample was taken
};

#endif // TYPES_H
