# PROJECT PROPOSAL

## Smart Home Automation and Security System using ATmega328P

| Field | Detail |
|---|---|
| **Course** | CSE 331 — Microprocessor Interfacing & Embedded System |
| **Project title** | Smart Home Automation and Security System using ATmega328P |
| **Author / Student** | **Asif Ahmed** |
| **Platform** | ATmega328P (Arduino Uno), 16 MHz, 5 V |
| **Category** | Embedded systems, sensor interfacing, home automation |
| **Duration** | 8 weeks (suggested) |
| **Date of submission** | December 2026 |

---

## 1. Abstract

Modern homes increasingly rely on embedded controllers that sense the physical world and
act on it automatically. This project proposes the design and implementation of a
low-cost smart home automation and security system based on the ATmega328P
microcontroller. The proposed system interfaces environmental sensors — a DHT11
temperature/humidity sensor, a PIR motion sensor and an LDR-based light sensor — with
output devices including a relay (for AC appliance/light control), a servo motor
(electronic door lock), a buzzer (alarm) and a 16x2 I2C LCD (human-machine interface).
The firmware uses polling for slow sensors, an external hardware interrupt for motion
detection, ADC conversion for light level, PWM for servo positioning and I2C for the
display. A non-blocking state machine provides HOME, AWAY (armed) and ALERT modes with
manual push-button and serial-command override. The project demonstrates the core
interfacing concepts of CSE 331 and produces an affordable, extendable prototype
suitable for real-world deployment.

---

## 2. Introduction and Motivation

Microprocessors and microcontrollers form the backbone of everyday embedded products.
A home automation controller is an ideal capstone vehicle for CSE 331 because it
combines digital input/output, analog acquisition, interrupts, serial communication,
actuator driving and real-time decision-making in a single, visually demonstrable
system.

Commercial smart-home systems are often expensive, proprietary and cloud-dependent.
An ATmega328P-based controller is inexpensive, locally autonomous (works without
internet), and completely transparent — every line of firmware and every wire can be
studied and modified by a student. The motivation of this work is therefore to build a
complete, documented, open reference design that covers the full chain:

```
SENSING  →  CONDITIONING  →  MCU DECISION  →  DRIVING  →  ACTUATION  →  FEEDBACK
```

---

## 3. Problem Statement

Conventional lighting and security setups suffer from the following limitations:

1. Lights remain ON in well-lit rooms, wasting energy.
2. Fire/over-temperature conditions are detected too late, with no local warning.
3. Intrusion is only noticed after the event; no automatic local alarm is raised.
4. Manual switches offer no remote/serial override or status visibility.
5. Existing solutions are costly and difficult to study or modify.

The project addresses these by implementing an autonomous controller that senses light,
temperature, humidity and motion; decides locally; actuates lights, lock and alarm; and
presents status on LCD and serial console.

---

## 4. Objectives

1. Interface a DHT11 sensor and parse its single-wire digital data on a GPIO pin.
2. Interface a PIR sensor using an external interrupt (INT1) for immediate response.
3. Acquire ambient light through the on-chip 10-bit ADC using an LDR voltage divider.
4. Drive a 5 V relay module safely to switch a lighting load.
5. Generate PWM with Timer1 to position a servo motor acting as a door lock.
6. Communicate with a 16x2 LCD over I2C (TWI) at 100 kHz.
7. Implement a debounced button interface and a multi-mode finite state machine.
8. Provide a serial command interface for monitoring and manual override.
9. Document the complete design, schematic, code and test results.

---

## 5. Scope

### In scope
- Standalone 5 V embedded controller using ATmega328P / Arduino Uno.
- Four sensor inputs: DHT11, PIR, LDR, two push buttons.
- Four outputs: relay, servo, buzzer, LCD + status LED.
- Local decision-making and alarms; no cloud dependency.
- Simulation in Tinkercad or Proteus, then hardware prototype.

### Out of scope
- PCB fabrication and enclosure design (breadboard prototype only).
- Wi-Fi/IoT gateway, mobile app and cloud dashboard (listed as future work).
- Mains wiring design; AC loads are represented by a low-voltage demonstration lamp.

---

## 6. System Architecture (Proposed)

```
                     +---------------------------+
  DHT11 (D2)  ------>|  Digital sensor / 1-wire  |
  PIR  (D3-INT1) --->|  External interrupt       |
  LDR  (A0) ------->|  10-bit ADC                |      ATmega328P
  BTN  (D7,D8) ---->|  Digital IN (pull-up)      |     16 MHz / 5 V
                     |                           |
                     |   State machine + control |
                     |                           |
  LCD  (A4/A5 I2C) <+|  TWI / I2C master         |
  Relay(D4)        <+|  Digital OUT (active-low) |
  Buzzer(D5)       <+|  PWM / digital OUT        |
  Servo(D6)        <+|  Timer1 PWM               |
  LED  (D13)       <+|  Digital OUT              |
  PC   (D0/D1)     <+|  UART @ 9600 baud         |
                     +---------------------------+
```

**Modes:** HOME (light automation only), AWAY (armed — motion alarm), ALERT
(fire or intrusion — buzzer pattern, LCD warning, 15 s latch).

---

## 7. Hardware Requirements (Bill of Materials)

| Item | Specification | Qty | Purpose |
|---|---|---|---|
| ATmega328P board | Arduino Uno | 1 | Main controller |
| DHT11 | 0–50 °C, 20–90 % RH | 1 | Environment sensing |
| HC-SR501 PIR | 5 V, digital out | 1 | Motion/intrusion |
| LDR + 10 kΩ | Photoresistor divider | 1 | Ambient light |
| Relay module | 1-ch, 5 V, active-low | 1 | Appliance switching |
| SG90 servo | 5 V, PWM control | 1 | Door lock |
| Buzzer | 5 V active | 1 | Audible alert |
| LCD 16x2 + I2C | PCF8574, addr 0x27 | 1 | HMI / status |
| Push button | Tactile | 2 | Manual override |
| Resistors/LEDs | 330 Ω, 10 kΩ | — | Limiting/pull-up |
| Supply | 5 V / ≥1 A | 1 | System power |

---

## 8. Software Requirements

- Arduino IDE 1.8.x / 2.x with Arduino AVR Boards core.
- Libraries: `DHT`, `Servo`, `Wire`, `LiquidCrystal_I2C`.
- Serial Monitor (9600 baud) or the provided `tools/serial_monitor.py`.
- Optional: Tinkercad Circuits or Proteus + Arduino library for pre-hardware simulation.

---

## 9. Interfacing Techniques to be Demonstrated

1. **Digital input with internal pull-up** — debounced buttons.
2. **External hardware interrupt** — PIR rising edge on INT1.
3. **Analog-to-digital conversion** — LDR divider on ADC0, 10-bit resolution.
4. **PWM timer output** — servo angle via 50 Hz, 1–2 ms pulse (Timer1 / Servo library).
5. **I2C/TWI master** — LCD backpack at 0x27.
6. **Relay isolation/driving** — transistor driver, flyback diode, active-low logic.
7. **Single-wire sensor protocol** — DHT11 timing and data parsing via library.
8. **UART serial communication** — telemetry and command interface.
9. **Non-blocking scheduling** — `millis()` based periodic tasks and state machine.

---

## 10. Methodology & Work Plan

| Week | Activity | Deliverable |
|---|---|---|
| 1 | Literature review, finalise block diagram and BOM | Approved proposal |
| 2 | Study datasheets; design circuit and pin map | Schematic document |
| 3 | Simulate sensors (DHT11, PIR, LDR) in Tinkercad | Sensor test logs |
| 4 | Simulate/interface outputs (relay, servo, buzzer, LCD) | Actuator test logs |
| 5 | Implement modular firmware and state machine | Source code v1.0 |
| 6 | Integrate all modules; add serial commands | Source code v2.0 |
| 7 | System testing, threshold tuning, bug fixes | Test results table |
| 8 | Documentation, report and final demo | Final report & demo |

---

## 11. Expected Outcomes

- A working breadboard prototype that automates lighting, locks a door and raises alarms.
- Complete, modular and commented source code for the ATmega328P.
- Documented schematic, pin mapping and power calculations.
- A test report showing sensor accuracy, relay operation and alarm response times.
- Demonstration of all major CSE 331 interfacing concepts in one system.

---

## 12. Applications

- Energy-efficient home and Hostel room lighting.
- Low-cost intrusion/fire alert for homes, shops and labs.
- Teaching kit for microprocessor interfacing and embedded systems labs.
- Base platform for later IoT/greenhouse/elder-care extensions.

---

## 13. Limitations

- DHT11 has modest accuracy and a ~1–2 s sampling interval.
- PIR sensors have blind spots and need a warm-up period (~30–60 s).
- No internet connectivity in the base version; alerts are local only.
- Relay switching of mains voltage requires strict safety supervision.
- Servo lock is a demonstration mechanism, not a certified physical security device.

---

## 14. Conclusion

The proposed Smart Home Automation and Security System is a feasible, low-cost and
instructive project that integrates the full range of interfacing techniques taught in
CSE 331. It provides a practical platform for demonstrating sensing, decision-making,
actuation and human-machine interaction using the ATmega328P.

---

## 15. References (proposal level)

1. ATMEL, *ATmega328P Datasheet* — 8-bit AVR RISC Microcontroller, 2015.
2. Adafruit, *DHT11/DHT22 Sensor Library and Datasheet*.
3. Arduino, *Arduino Uno Rev3 Datasheet / Reference*.
4. NXP, *PCF8574 Remote 8-Bit I/O Expander for I2C Bus*.
5. Microchip, *AVR Timer1 / PWM Application Notes*.

*(Full reference list with links is in `docs/References.md`.)*

---

**Submitted by:**  

_______________________________  
**Asif Ahmed**  
CSE 331 — Microprocessor Interfacing & Embedded System  

**Date:** December 2026
