# Smart Home Automation & Security System — ATmega328P (Arduino Uno)

**Course:** CSE 331 — Microprocessor Interfacing & Embedded System  
**Author:** Asif Ahmed  
**Platform:** ATmega328P (Arduino Uno)  
**Language:** Embedded C/C++ (Arduino framework)

---

## 1. Project Summary

A low-cost, standalone smart-home controller built around the ATmega328P. The system
continuously senses its environment (temperature, humidity, ambient light and motion),
drives AC/home appliances through a relay, controls a servo-based door lock, sounds a
buzzer on abnormal events, and reports status on a 16x2 I2C LCD and a serial console.

It is designed as a **teaching / demonstration project** for CSE 331 because it
exercises almost every interfacing technique in the syllabus:

| Concept | Where it is used |
|---|---|
| Digital I/O | Relay driver, buzzer, status LED, push buttons |
| External interrupts | PIR sensor on INT1 (D3) |
| ADC (10-bit successive approximation) | LDR light sensor on A0 |
| PWM / Timer1 | Servo motor position control |
| I2C (TWI) | 16x2 LCD (PCF8574 backpack, 0x27) |
| Sensor interfacing | DHT11 (single-wire digital protocol) |
| Timer-based non-blocking scheduling | `millis()` state machine |
| Debouncing & state machines | Manual arm/disarm and door buttons |

---

## 2. Repository Layout

```
SmartHomeAutomation_ATmega328P/
├── README.md                          ← you are here
├── proposal/
│   ├── Proposal_Asif_Ahmed.md         ← project proposal (author: Asif Ahmed)
│   └── Proposal_Asif_Ahmed.docx       ← Word-ready version for submission
├── docs/
│   ├── Project_Report.md              ← full technical report
│   ├── Project_Report.docx            ← Word-ready version for submission
│   ├── Circuit_and_Schematics.md      ← wiring, netlist, schematic, power budget
│   ├── Circuit_and_Schematics.docx
│   ├── References.md                  ← datasheets & further reading
│   └── References.docx
├── src/
│   └── SmartHomeAutomation/
│       ├── SmartHomeAutomation.ino    ← main sketch / state machine
│       ├── config.h                   ← pin map & tuning constants
│       ├── types.h                    ← shared data types
│       ├── sensors.h / sensors.cpp    ← DHT11, PIR (ISR), LDR (ADC)
│       ├── actuators.h / actuators.cpp← relay, servo lock, buzzer, LED
│       └── display.h / display.cpp    ← I2C LCD driver wrapper
├── tools/
│   ├── serial_monitor.py              ← optional PC-side test utility
│   └── md_to_docx.py                  ← regenerate Word documents from Markdown
└── simulation/
    ├── Tinkercad_Proteus_Notes.md     ← how to simulate the circuit
    └── Tinkercad_Proteus_Notes.docx
```

---

## 3. Hardware Required

| # | Component | Qty | Note |
|---|---|---|---|
| 1 | Arduino Uno / ATmega328P board | 1 | 16 MHz, 5 V logic |
| 2 | DHT11 temperature & humidity sensor | 1 | Digital, single-wire |
| 3 | PIR motion sensor (HC-SR501) | 1 | Output to INT1 |
| 4 | LDR + 10 kΩ resistor | 1 each | Voltage divider to A0 |
| 5 | 5 V relay module (1-channel, active-low) | 1 | Drives AC lamp/appliance |
| 6 | Micro servo (SG90 / MG995) | 1 | Door lock mechanism |
| 7 | Active buzzer / piezo + driver | 1 | Alarm output |
| 8 | 16x2 LCD with I2C backpack (PCF8574) | 1 | Address 0x27 |
| 9 | Push buttons | 2 | ARM/DISARM, LOCK/UNLOCK |
| 10 | LEDs + 330 Ω resistors | 2 | Status indicators |
| 11 | Breadboard, jumpers, 5 V supply | — | See power notes in docs |

> **Mains safety:** The relay contacts may switch 220 V AC. Only wire the AC side if
> you are supervised by a lab instructor. For the demo, drive a low-voltage lamp/LED.

---

## 4. Software / Libraries

Install these through **Arduino IDE → Tools → Manage Libraries**:

- `DHT sensor library` (Adafruit) — also installs `Adafruit Unified Sensor`
- `Servo` (bundled with Arduino IDE)
- `Wire` (bundled)
- `LiquidCrystal_I2C` (by John Rickman / fjromero) — or adapt to your LCD library

No library is needed for the relay, buzzer, buttons, LDR or PIR.

---

## 5. Quick Start

1. Open `src/SmartHomeAutomation/SmartHomeAutomation.ino` in Arduino IDE.
2. Keep all `.h` and `.cpp` files in the **same folder** as the `.ino` file.
3. Select **Board: Arduino Uno**, correct **Port**, then **Upload**.
4. Open the Serial Monitor at **9600 baud**.
5. Follow the on-screen LCD and serial menu.

### Serial commands

| Key | Action |
|---|---|
| `H` | Print help |
| `A` | ARM the system (AWAY mode — motion triggers alarm) |
| `D` | DISARM (HOME mode) |
| `U` | Unlock the door servo |
| `L` | Lock the door servo |
| `R` | Toggle the light relay manually (auto resumes after 30 s) |
| `S` | Print a one-shot sensor snapshot |
| `B` | Toggle buzzer test |

### Expected behaviour

- **Dark room** → light relay turns ON automatically (LDR threshold).
- **temperature ≥ 40 °C** → fire alert: buzzer pattern + LCD warning.
- **ARMED + motion** → security alert with 15 s latch.
- **Button D7** toggles ARM/DISARM; **button D8** toggles the door lock.
- Every reading is printed to Serial Monitor in a parseable `KEY=value` form.

---

## 6. Documents

- [Proposal](proposal/Proposal_Asif_Ahmed.md) — objectives, scope, methodology, timeline.
- [Full Project Report](docs/Project_Report.md) — design, interfacing theory, testing, results.
- [Circuit & Schematics](docs/Circuit_and_Schematics.md) — pin map, netlist, ASCII schematic, power budget.
- [References](docs/References.md) — datasheets and standards.
- [Simulation Notes](simulation/Tinkercad_Proteus_Notes.md) — Tinkercad / Proteus setup.

> The `.docx` files are generated from the Markdown sources with
> `python tools/md_to_docx.py input.md output.docx` (requires `python-docx`).
> Edit the Markdown first, then regenerate the Word files.

---

## 7. Author

**Asif Ahmed** — CSE 331, Microprocessor Interfacing & Embedded System.

Feel free to adapt pin numbers and thresholds in `config.h` for your own lab hardware.
