/*
 * SmartHomeAutomation.ino — Main sketch / application state machine
 * ---------------------------------------------------------------------------
 * Project : Smart Home Automation and Security System using ATmega328P
 * Course  : CSE 331 — Microprocessor Interfacing & Embedded System
 * Author  : Asif Ahmed
 *
 * This file ties together the sensor, actuator and display modules. All timing
 * is non-blocking (millis-based): there are no delay() calls in the main loop,
 * so interrupts, buttons and serial commands remain responsive.
 */
#include <Arduino.h>

#include "config.h"
#include "types.h"
#include "sensors.h"
#include "actuators.h"
#include "display.h"

// ---------------------------------------------------------------------------
// Global application state
// ---------------------------------------------------------------------------
static SensorData g_data = { 0.0f, 0.0f, 0, false, false, false, 0UL };
static SystemMode g_mode         = MODE_HOME;
static bool       g_armed        = false;
static bool       g_fireAlert    = false;
static bool       g_securityAlert = false;
static bool       g_sensorsReady = false;
static bool       g_heartbeat    = false;

static unsigned long g_lastSensorMs    = 0;
static unsigned long g_lastDisplayMs   = 0;
static unsigned long g_lastHeartbeatMs = 0;
static unsigned long g_manualUntilMs   = 0;   // manual relay override expiry
static unsigned long g_alertUntilMs    = 0;   // motion alert latch expiry
static unsigned long g_buzzerTestUntil = 0;

// Debounced button helper
struct DebouncedButton {
  uint8_t       pin;
  bool          lastRaw;    // raw level from previous scan
  bool          state;      // settled (debounced) state: true = released
  unsigned long lastChange; // time of last raw transition
};
static DebouncedButton g_armBtn  = { PIN_BTN_ARM,  true, true, 0 };
static DebouncedButton g_doorBtn = { PIN_BTN_DOOR, true, true, 0 };

// Serial command buffer
static char    g_cmdBuf[16];
static uint8_t g_cmdLen = 0;

// ---------------------------------------------------------------------------
// Debounced button scan — returns true once per settled press/release change
// ---------------------------------------------------------------------------
static bool buttonScan(DebouncedButton& b)
{
  bool raw = digitalRead(b.pin);                 // INPUT_PULLUP: LOW = pressed
  if (raw != b.lastRaw) {
    b.lastRaw    = raw;
    b.lastChange = millis();
  }
  if ((millis() - b.lastChange) >= BTN_DEBOUNCE_MS && raw != b.state) {
    b.state = raw;
    return true;                                 // settled transition occurred
  }
  return false;
}

// ---------------------------------------------------------------------------
// Serial helpers
// ---------------------------------------------------------------------------
static void printHelp()
{
  Serial.println(F("=== Smart Home Commands ==="));
  Serial.println(F("H Help        A Arm(AWAY)    D Disarm(HOME)"));
  Serial.println(F("U Unlock door L Lock door    R Toggle light"));
  Serial.println(F("S Snapshot    B Buzzer test"));
}

static void printSnapshot()
{
  Serial.print(F("T="));   Serial.print(g_data.temperature, 1);
  Serial.print(F(" H="));  Serial.print(g_data.humidity, 0);
  Serial.print(F(" L="));  Serial.print(g_data.lightRaw);
  Serial.print(F(" DARK=")); Serial.print(g_data.lightDark ? 1 : 0);
  Serial.print(F(" MOTION=")); Serial.print(g_data.motion ? 1 : 0);
  Serial.print(F(" MODE="));
  Serial.print(g_mode == MODE_ALERT ? F("ALERT") :
               (g_mode == MODE_AWAY ? F("AWAY") : F("HOME")));
  Serial.print(F(" DOOR=")); Serial.print(actuators_doorLocked() ? F("LOCK") : F("OPEN"));
  Serial.print(F(" LIGHT=")); Serial.println(actuators_lightState() ? F("ON") : F("OFF"));
}

static void handleCommand(char cmd)
{
  switch (cmd) {
    case 'H':
      printHelp();
      break;
    case 'A':
      g_armed = true;
      g_securityAlert = false;
      Serial.println(F("INFO:ARMED (AWAY)"));
      break;
    case 'D':
      g_armed = false;
      g_securityAlert = false;
      g_alertUntilMs = 0;
      Serial.println(F("INFO:DISARMED (HOME)"));
      break;
    case 'U':
      actuators_door(false);
      Serial.println(F("INFO:DOOR UNLOCKED"));
      break;
    case 'L':
      actuators_door(true);
      Serial.println(F("INFO:DOOR LOCKED"));
      break;
    case 'R':
      actuators_light(!actuators_lightState());
      g_manualUntilMs = millis() + MANUAL_OVERRIDE_MS;  // suspend auto mode
      Serial.print(F("INFO:LIGHT MANUAL -> "));
      Serial.println(actuators_lightState() ? F("ON") : F("OFF"));
      break;
    case 'S':
      printSnapshot();
      break;
    case 'B':
      g_buzzerTestUntil = millis() + BUZZER_TEST_MS;
      Serial.println(F("INFO:BUZZER TEST"));
      break;
    default:
      Serial.print(F("INFO:UNKNOWN CMD "));
      Serial.println(cmd);
      break;
  }
}

static void processSerial()
{
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    if (c == '\n' || c == '\r') {
      if (g_cmdLen > 0) {
        g_cmdBuf[g_cmdLen] = '\0';
        handleCommand(g_cmdBuf[0]);
        g_cmdLen = 0;
      }
    } else if (g_cmdLen < sizeof(g_cmdBuf) - 1) {
      if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
      g_cmdBuf[g_cmdLen++] = c;
    }
  }
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------
void setup()
{
  Serial.begin(BAUD_RATE);

  pinMode(PIN_BTN_ARM,  INPUT_PULLUP);
  pinMode(PIN_BTN_DOOR, INPUT_PULLUP);

  actuators_init();     // relay OFF, buzzer off, door locked, LED off
  sensors_init();       // DHT11, PIR interrupt (INT1), ADC pin
  display_init();       // I2C LCD splash screen

  Serial.println(F("SmartHome v1.0 — ATmega328P"));
  Serial.println(F("Author: Asif Ahmed (CSE 331)"));
  Serial.println(F("Type H for command help."));
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------
void loop()
{
  const unsigned long now = millis();

  // 1) Serial commands -------------------------------------------------------
  processSerial();

  // 2) Debounced buttons ----------------------------------------------------
  if (buttonScan(g_armBtn) && !g_armBtn.state) {          // pressed
    g_armed = !g_armed;
    g_securityAlert = false;
    Serial.println(g_armed ? F("INFO:ARMED (button)") : F("INFO:DISARMED (button)"));
  }
  if (buttonScan(g_doorBtn) && !g_doorBtn.state) {        // pressed
    actuators_door(!actuators_doorLocked());
    Serial.println(actuators_doorLocked() ? F("INFO:DOOR LOCKED (button)")
                                          : F("INFO:DOOR OPENED (button)"));
  }

  // 3) Periodic sensor sampling (DHT11 requires >= 1 s) ---------------------
  if (now - g_lastSensorMs >= SENSOR_PERIOD_MS) {
    g_lastSensorMs = now;
    g_data = sensors_read();
    g_sensorsReady = true;
    printSnapshot();
  }

  // 4) Decision logic / state machine --------------------------------------
  // Fire / over-temperature alert (latches until the condition clears).
  if (g_sensorsReady && g_data.dhtValid &&
      (g_data.temperature >= TEMP_ALERT_C || g_data.humidity >= HUMID_ALERT_PCT)) {
    if (!g_fireAlert) {
      g_fireAlert = true;
      Serial.println(F("ALERT:FIRE / OVER-TEMPERATURE"));
    }
    g_alertUntilMs = 0;
  } else if (g_fireAlert) {
    g_fireAlert = false;
    Serial.println(F("INFO:FIRE CONDITION CLEARED"));
  }

  // Motion event captured by the PIR interrupt.
  if (g_data.motion) {
    Serial.println(F("INFO:MOTION DETECTED"));
    if (g_armed && !g_fireAlert) {
      g_securityAlert = true;
      g_alertUntilMs = now + MOTION_LATCH_MS;
      Serial.println(F("ALERT:INTRUSION"));
    }
  }
  if (g_securityAlert && now >= g_alertUntilMs) {
    g_securityAlert = false;
    Serial.println(F("INFO:SECURITY ALERT TIMED OUT"));
  }

  g_mode = (g_fireAlert || g_securityAlert) ? MODE_ALERT
                                            : (g_armed ? MODE_AWAY : MODE_HOME);

  // 5) Light automation (suspended for MANUAL_OVERRIDE_MS after 'R') --------
  if (g_sensorsReady && now >= g_manualUntilMs) {
    actuators_light(g_data.lightDark);   // dark -> relay ON
  }

  // 6) Buzzer / alarm patterns ----------------------------------------------
  if (g_fireAlert || g_securityAlert) {
    actuators_alarmTick(g_fireAlert);
  } else if (g_buzzerTestUntil > now) {
    actuators_buzzerOn();
  } else {
    actuators_buzzerOff();
  }

  // 7) Display refresh ------------------------------------------------------
  if (now - g_lastDisplayMs >= DISPLAY_PERIOD_MS) {
    g_lastDisplayMs = now;
    display_status(g_data, g_mode, actuators_lightState(),
                   actuators_doorLocked(), g_fireAlert, g_securityAlert);
  }

  // 8) Heartbeat LED --------------------------------------------------------
  if (now - g_lastHeartbeatMs >= HEARTBEAT_MS) {
    g_lastHeartbeatMs = now;
    g_heartbeat = !g_heartbeat;
    actuators_statusLed(g_heartbeat);
  }
}
