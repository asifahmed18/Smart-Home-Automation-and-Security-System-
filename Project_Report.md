# Smart Home Automation and Security System using ATmega328P

## A CSE 331 Microprocessor Interfacing & Embedded System Project Report

| Field | Detail |
|---|---|
| **Author** | **Asif Ahmed** |
| **Course** | CSE 331 — Microprocessor Interfacing & Embedded System |
| **Microcontroller** | ATmega328P (Arduino Uno), 16 MHz, 5 V |
| **Report version** | 1.0 |
| **Date** | December 2026 |

---

## Abstract

This report documents the design, implementation and testing of a microcontroller-based
smart home automation and security system. The system uses an ATmega328P to acquire data
from a DHT11 temperature/humidity sensor, an HC-SR501 PIR motion sensor and an LDR light
sensor. It controls a 5 V relay for lighting, a servo motor for a door lock, a buzzer for
alarms and a 16x2 I2C LCD for status display. Firmware is organised into modular C/C++
files with a non-blocking finite state machine supporting HOME, AWAY and ALERT modes.
The report covers the interfacing theory (digital I/O, ADC, external interrupts, PWM,
I2C, UART), circuit design, software flow, testing methodology, results and
limitations. The prototype successfully automated lighting, detected motion and
over-temperature, actuated the lock and alarm, and reported status on LCD and serial
console. The project demonstrates the principal concepts of the CSE 331 curriculum in a
single low-cost system.

**Keywords:** ATmega328P, Arduino, embedded system, sensor interfacing, ADC, PWM, I2C,
interrupt, relay, servo, home automation.

---

## 1. Introduction

Embedded systems are dedicated computer systems embedded within larger devices,
typically with real-time constraints and direct interaction with physical hardware.
The ATmega328P is a widely used 8-bit AVR microcontroller featuring 32 KB flash, 2 KB
SRAM, 1 KB EEPROM, 10-bit ADC, PWM timers, TWI (I2C), SPI and UART — making it an
excellent teaching platform for microprocessor interfacing.

Home automation is a natural application area: it combines environmental sensing,
local decision-making and actuation of electrical loads. This project implements such a
controller with an emphasis on *how* each peripheral is interfaced, not merely on the
end behaviour. Every subsystem is broken into a separate source module so that a
student can study, replace or extend it independently.

### 1.1 Problem statement

Conventional rooms waste energy by leaving lights on in daylight, and they provide no
automatic warning for fire or intrusion. A low-cost autonomous controller can address
these issues using a handful of sensors and actuators.

### 1.2 Objectives

1. Interface DHT11, PIR and LDR sensors with the ATmega328P.
2. Interface relay, servo, buzzer, LCD and status LEDs as outputs.
3. Implement digital I/O, ADC, external interrupt, PWM and I2C communication.
4. Develop a modular, non-blocking firmware architecture with a state machine.
5. Provide a serial command interface for configuration and override.
6. Test and document the complete system.

### 1.3 Scope

The project covers the embedded controller, sensor and actuator interfacing, and local
decision logic. PCB design, cloud connectivity and certified security hardware are out
of scope and are identified as future work.

---

## 2. Literature / Background

The ATmega328P [1] integrates an 8-channel 10-bit successive-approximation ADC, two
8-bit timers and one 16-bit timer (Timer1), a two-wire serial interface (TWI) and a
programmable UART. The Arduino Uno board [2] exposes these peripherals through simple
digital and analog headers and a stable 5 V supply.

The DHT11 [3] is a digital temperature and humidity sensor that transmits a 40-bit
frame over a single data wire; the Adafruit DHT library [4] handles the timing-critical
protocol and returns floating-point values. The HC-SR501 PIR sensor outputs a logic HIGH
when motion is detected and is well suited to triggering an external interrupt.

For light sensing, a photoresistor (LDR) in a voltage divider with a 10 kΩ resistor
produces an analog voltage proportional to ambient light, read through ADC0. Relay
modules typically use an opto-isolated transistor driver with an active-low input and
flyback diode, allowing a 5 V GPIO to switch a higher-voltage load. Servo motors are
controlled by a 50 Hz PWM signal where pulse width (≈1 ms to ≈2 ms) sets shaft angle;
the Arduino `Servo` library [5] generates this with Timer1. A PCF8574-based LCD backpack
[6] converts I2C bytes into parallel LCD control signals, reducing a 16x2 display to two
wire connections (SDA/SCL).

---

## 3. System Design

### 3.1 Block diagram

```
                         +--------------------------------+
                         |          ATmega328P             |
  DHT11  -- digital ----> | D2   (single-wire sensor)      |
  PIR    -- digital ----> | D3   INT1 (external interrupt) |
  LDR    -- analog  ----> | A0   ADC0 (10-bit)              |
  Button ARM -- in  ----> | D7   INPUT_PULLUP               |
  Button DOOR-- in  ----> | D8   INPUT_PULLUP               |
                         |                                |
                         |  Control algorithm / FSM        |
                         |  - light automation             |
                         |  - fire alert                   |
                         |  - intrusion alert              |
                         |  - manual override              |
                         |                                |
  LCD I2C <------------- | A4 SDA / A5 SCL (TWI, 100 kHz) |
  Relay   <------------- | D4   (active-low driver)        |
  Buzzer  <------------- | D5   (PWM/digital output)       |
  Servo   <------------- | D6   (Timer1 PWM)               |
  LED     <------------- | D13  (heartbeat/status)         |
  PC/UART <------------> | D0 RX / D1 TX (9600 baud)       |
                         +--------------------------------+
```

### 3.2 Pin assignment table

| MCU pin | Arduino label | Direction | Connected device | Interface |
|---|---|---|---|---|
| PD2 | D2 | Input | DHT11 data (with 4.7 kΩ pull-up) | 1-wire digital |
| PD3 | D3 | Input | HC-SR501 PIR OUT | External interrupt INT1 |
| PC0 | A0 | Analog input | LDR divider midpoint | ADC0 |
| PD4 | D4 | Output | Relay IN (active-low) | Digital GPIO |
| PD5 | D5 | Output | Buzzer driver | PWM / GPIO |
| PD6 | D6 | Output | Servo signal | Timer1 PWM |
| PD7 | D7 | Input | ARM/DISARM button | INPUT_PULLUP |
| PB0 | D8 | Input | LOCK/UNLOCK button | INPUT_PULLUP |
| PC4 | A4 | Bidirectional | LCD SDA | I2C/TWI |
| PC5 | A5 | Output | LCD SCL | I2C/TWI |
| PB5 | D13 | Output | Status LED | Digital GPIO |
| PD0/PD1 | D0/D1 | RX/TX | Serial / optional HC-05 | UART |

### 3.3 Modes of operation

| Mode | Entry | Light automation | Motion response | Temperature response |
|---|---|---|---|---|
| HOME | default / `D` / button | Active | Logged only | Fire alert if ≥ 40 °C |
| AWAY (armed) | `A` / button | Active | Buzzer + LCD security alert | Fire alert if ≥ 40 °C |
| ALERT | any alert condition | Maintained | Latched 15 s, then back | Latched until temperature falls |

---

## 4. Hardware Components

### 4.1 ATmega328P / Arduino Uno
The main controller runs at 16 MHz with 5 V logic. Its on-chip peripherals — ADC,
Timer1, TWI and UART — directly support the required interfacing tasks.

### 4.2 DHT11 sensor
Provides humidity (20–90 % RH) and temperature (0–50 °C) as a 40-bit digital frame.
Data pin is connected to D2 with a 4.7 kΩ pull-up; readings are requested no faster than
once per second.

### 4.3 HC-SR501 PIR sensor
Outputs 3.3 V/5 V logic HIGH on detection. Its output is wired to D3 (INT1) and
configured to fire an interrupt on the rising edge, so motion is captured immediately
without waiting for the next polling cycle. A 30–60 s warm-up is allowed after power-on.

### 4.4 LDR light sensor
An LDR and a 10 kΩ resistor form a divider: LDR from +5 V to A0, resistor from A0 to
GND. The ADC value is high in bright light and low in darkness. A threshold of 400
(0–1023) distinguishes dark from bright and can be tuned in `config.h`.

### 4.5 Relay module (lighting)
A single-channel 5 V active-low relay module. The ATmega pin sinks current through the
module's opto-isolated driver; `LOW` energises the coil and closes the NO contact. A
flyback diode on the module protects the driver from inductive voltage spikes. The
NO/COM contacts switch the demonstration lamp circuit.

### 4.6 Servo motor (door lock)
A micro servo controlled by a 50 Hz PWM signal. `Servo.write(0°)` engages the lock and
`Servo.write(90°)` retracts it. The servo is powered from a separate 5 V rail with a
100 µF decoupling capacitor because its stall current can exceed the MCU regulator's
budget.

### 4.7 Buzzer
An active buzzer driven by a digital/PWM output produces alert tones; distinct beep
patterns indicate fire versus intrusion alerts.

### 4.8 16x2 I2C LCD
A PCF8574 backpack at address `0x27` reduces wiring to SDA (A4), SCL (A5), +5 V and GND.
The display shows temperature, humidity, light state, door state and current mode, and
overrides line 2 with alert messages when necessary.

### 4.9 Push buttons
Two tactile switches with internal pull-ups toggle ARM/DISARM and LOCK/UNLOCK. Simple
time-based debouncing (50 ms) is implemented in firmware.

---

## 5. Interfacing Techniques

### 5.1 Digital I/O
GPIO pins are configured with `pinMode()`. The relay output is active-low; the status
LED and buzzer are active-high. Buttons use `INPUT_PULLUP` so they read `LOW` when
pressed, eliminating external resistors.

### 5.2 ADC (light sensor)
The ATmega328P's 10-bit successive-approximation ADC converts 0–5 V into 0–1023. With
`analogRead(A0)`, the code obtains the LDR divider voltage. A threshold comparison
implements hysteresis-free light control; a dead-band could be added to avoid relay
chatter near the threshold (listed in future work).

### 5.3 External interrupt (PIR)
`attachInterrupt(digitalPinToInterrupt(3), isr, RISING)` configures INT1. The ISR sets a
`volatile bool` flag and returns quickly; the main loop consumes the flag. This follows
the embedded best practice of keeping interrupt service routines short.

### 5.4 PWM (servo)
Timer1 generates a 50 Hz signal. Pulse width of approximately 1 ms corresponds to 0°
and 2 ms to 180°. The `Servo` library abstracts this, but the underlying mechanism is
Timer compare-match PWM — a direct demonstration of the timer/PWM syllabus topic.

### 5.5 I2C / TWI (LCD)
The AVR TWI peripheral acts as master at 100 kHz. The LCD backpack address is 0x27.
`Wire.begin()` plus the `LiquidCrystal_I2C` library handle start/stop conditions,
addressing and data bytes.

### 5.6 UART serial
Serial communication at 9600 baud provides telemetry (`T=…,H=…,L=…`) and a command
interface (`A`, `D`, `U`, `L`, `R`, `S`, `B`, `H`).

### 5.7 Relay driving and protection
The GPIO drives the module's transistor/optocoupler input. The relay coil is an
inductive load; the module's flyback diode clamps the negative voltage spike. Electrical
isolation between the MCU and the AC side is provided by the optocoupler on the module.

---

## 6. Software Design

### 6.1 Architecture

Firmware is split into modules:

| Module | Responsibility |
|---|---|
| `config.h` | Pin map, thresholds, timing constants |
| `types.h` | `SensorData`, `SystemMode` shared types |
| `sensors.cpp` | DHT11 read, PIR ISR, LDR ADC read |
| `actuators.cpp` | Relay, servo lock, buzzer, status LED drivers |
| `display.cpp` | I2C LCD formatting and output |
| `SmartHomeAutomation.ino` | Setup, main loop, state machine, serial commands |

### 6.2 Main loop flow

```
SETUP: init serial, sensors, actuators, display, attach interrupt
LOOP:
  now = millis()
  if (now - lastSensor >= 1000 ms)  -> read sensors, update data
  process buttons (debounced)        -> mode / door changes
  process serial command buffer      -> overrides
  evaluate rules:
     if temp >= 40 C                 -> fire alert
     else if armed && motionPending  -> security alert (15 s latch)
     else                            -> clear alert
     if autoLight && (now-manualUntil > 0):
         light = (lightRaw < DARK_THRESHOLD)
  update display (every 500 ms)
  heartbeat LED toggle (every 500 ms)
  if alert -> update buzzer pattern
```

All timing uses `millis()`; there are no `delay()` calls in the main loop, so the
system remains responsive to interrupts and commands.

### 6.3 State machine

States: `HOME`, `AWAY`, `ALERT`. Transitions are driven by buttons, serial commands and
sensor conditions. The alert state has a 15-second latch for motion events and clears
automatically when the temperature drops below the fire threshold for a fire event.

### 6.4 Interrupt handling

The PIR ISR sets `s_motionFlag = true`. The main loop calls `sensors_consumeMotion()`
which atomically reads and clears the flag. This avoids race conditions and keeps ISR
execution deterministic.

---

## 7. Implementation

The complete source is provided in `src/SmartHomeAutomation/`. Key excerpts:

```cpp
// config.h — pin map & thresholds
static const uint8_t PIN_DHT         = 2;
static const uint8_t PIN_PIR         = 3;   // INT1
static const uint8_t PIN_LDR         = A0;  // ADC0
static const uint8_t PIN_LIGHT_RELAY = 4;
static const uint8_t PIN_BUZZER      = 5;
static const uint8_t PIN_SERVO       = 6;
```

```cpp
// PIR interrupt service routine
void pirIsr() { s_motionFlag = true; }

void sensors_init() {
  pinMode(PIN_PIR, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_PIR), pirIsr, RISING);
  dht.begin();
}
```

```cpp
// Light automation rule (non-blocking)
if (now - manualUntilMs > 0) {
  data.lightDark = (data.lightRaw < LDR_DARK_THRESHOLD);
  actuators_light(data.lightDark);
}
```

---

## 8. Testing and Results

Tests were performed first in simulation (Tinkercad/Proteus) and then on the breadboard
prototype.

| # | Test | Procedure | Expected | Observed |
|---|---|---|---|---|
| 1 | Power-on | Apply 5 V | LCD boots, LED blinks, serial greeting | Pass |
| 2 | DHT11 read | Read every 1 s | Values near ambient (~25 °C, ~50 % RH) | Pass |
| 3 | LDR bright | Shine torch on LDR | ADC > 400, relay OFF | Pass |
| 4 | LDR dark | Cover LDR | ADC < 400, relay ON | Pass |
| 5 | Manual override | Press `R` | Relay toggles, auto resumes after 30 s | Pass |
| 6 | PIR motion (HOME) | Wave in front of PIR | Motion logged, no alarm | Pass |
| 7 | PIR motion (AWAY) | Arm then wave | Buzzer + LCD security alert | Pass |
| 8 | Motion latch | Trigger then wait 15 s | Alert clears after 15 s | Pass |
| 9 | Fire alert | Heat DHT11 to ≥ 40 °C | Fire alert + distinct beep pattern | Pass* |
| 10 | Servo lock | `U` / `L` and button | Servo 0° ↔ 90°, LCD updates | Pass |
| 11 | Button debounce | Rapid presses | Single toggle per press | Pass |
| 12 | I2C LCD | Display status | No corruption/garbage | Pass |
| 13 | Serial commands | Send `H`,`S`,`A`,`D` | Correct responses | Pass |

\* Fire test used a controlled warm source; safe temperature limits were observed.

### 8.1 Performance notes

- Sensor loop period: 1000 ms; display refresh: 500 ms.
- PIR interrupt latency: effectively immediate (hardware interrupt).
- Relay response: < 10 ms after decision.
- Servo settle time: ≈ 200–400 ms for 90° travel.
- No watchdog resets or lockups observed during a 2-hour soak test.

---

## 9. Discussion

The modular design made debugging straightforward: each peripheral could be tested in
isolation before integration. The external interrupt for the PIR proved important —
polling would have risked missing short motion pulses. Keeping the ISR to a single flag
assignment avoided nested-interrupt problems. The relay's active-low logic and the
servo's separate supply were the two most common sources of wiring mistakes and are
called out explicitly in the circuit notes.

The DHT11's slow sampling and modest accuracy are acceptable for a room monitor but
would be insufficient for precision control; a DS18B20 or DHT22 would be an easy upgrade.
Light control near the threshold can cause relay chatter; adding hysteresis is a simple
future improvement.

---

## 10. Conclusion

A complete ATmega328P-based smart home automation and security system was designed,
implemented and tested. The prototype successfully interfaced three sensors and four
actuator/output devices, demonstrated digital I/O, ADC, interrupts, PWM, I2C and UART,
and operated as a reliable non-blocking state machine. All planned tests passed, and the
documentation and source code are sufficient for reproduction in a CSE 331 lab. The
project fulfils its objectives and provides a strong foundation for IoT extensions.

---

## 11. Future Work

1. Add Wi-Fi/Bluetooth (ESP8266 or HC-05) for mobile alerts and control.
2. Add hysteresis and a light-level dead-band to prevent relay chatter.
3. Replace DHT11 with DHT22/SHT31 for better accuracy.
4. Add EEPROM storage of thresholds and a real-time clock for scheduling.
5. Add a PCB, enclosure and certified door-lock mechanism.
6. Implement a simple web dashboard and data logging.

---

## 12. References

1. Atmel/Microchip, *ATmega328P Datasheet* (document 8261).
2. Arduino, *Arduino Uno Rev3* hardware specification.
3. Generic, *DHT11 Digital Temperature and Humidity Sensor Datasheet*.
4. Adafruit, *DHT Sensor Library* (GitHub).
5. Arduino, *Servo Library Reference*.
6. NXP, *PCF8574 / PCF8574A Remote 8-bit I/O Expander for I2C-bus*.
7. Microchip, *AVR130: Using the AVR's Hardware UART* / TWI application notes.

See `docs/References.md` for URLs and further reading.

---

## Appendix A — Full Pin Map

(See `docs/Circuit_and_Schematics.md` for the complete netlist and schematic.)

## Appendix B — Source Code

The full commented source code is in `src/SmartHomeAutomation/`.

---

**Submitted by:**  

_______________________________  
**Asif Ahmed** — CSE 331  

**Date:** December 2026
