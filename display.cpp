/*
 * display.cpp — 16x2 LCD via PCF8574 I2C backpack
 * Project : Smart Home Automation & Security System (ATmega328P)
 * Author  : Asif Ahmed — CSE 331
 *
 * Interfacing concept: AVR TWI (I2C) master at 100 kHz, LCD address 0x27.
 */
#include "display.h"
#include "config.h"

#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <string.h>

static LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);

void display_init()
{
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SmartHome v1.0");
  lcd.setCursor(0, 1);
  lcd.print("By Asif Ahmed");
}

void display_clear()
{
  lcd.clear();
}

// Write a string padded with spaces to the full line width (clears leftovers).
static void writeLine(uint8_t row, const char* text)
{
  lcd.setCursor(0, row);
  uint8_t i = 0;
  for (; i < LCD_COLS && text[i] != '\0'; ++i) {
    lcd.write(text[i]);
  }
  for (; i < LCD_COLS; ++i) {
    lcd.write(' ');
  }
}

void display_status(const SensorData& d,
                    SystemMode mode,
                    bool lightOn,
                    bool locked,
                    bool fireAlert,
                    bool securityAlert)
{
  char line1[LCD_COLS + 1];
  char line2[LCD_COLS + 1];

  // --- Line 1: temperature & humidity ------------------------------------
  if (!d.dhtValid) {
    strncpy(line1, "T:--.-C H:--%", sizeof(line1));
  } else {
    int whole = (int)d.temperature;
    int frac  = (int)((d.temperature - whole) * 10.0f + 0.5f);
    if (frac > 9) frac = 9;                 // guard against rounding to 10
    int hum   = (int)d.humidity;
    snprintf(line1, sizeof(line1), "T:%d.%dC H:%d%%", whole, frac, hum);
  }

  // --- Line 2: alert override, otherwise status --------------------------
  if (fireAlert) {
    strncpy(line2, "FIRE ALERT !!!", sizeof(line2));
  } else if (securityAlert || mode == MODE_ALERT) {
    strncpy(line2, "SECURITY ALERT!", sizeof(line2));
  } else {
    const char* l = lightOn ? "ON"  : "OFF";
    const char* k = locked  ? "LCK" : "OPN";
    const char* m = (mode == MODE_AWAY) ? "AWAY" : "HOME";
    snprintf(line2, sizeof(line2), "L:%s D:%s %s", l, k, m);
  }

  line1[LCD_COLS] = '\0';
  line2[LCD_COLS] = '\0';
  writeLine(0, line1);
  writeLine(1, line2);
}
