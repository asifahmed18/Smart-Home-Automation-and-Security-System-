# Circuit Design, Schematic and Wiring — Smart Home Automation (ATmega328P)

**Author:** Asif Ahmed | **Course:** CSE 331

---

## 1. Design Rules Followed

1. All devices share a common ground with the ATmega328P.
2. The MCU runs at 5 V logic; PIR output (3.3 V) is still recognised as logic HIGH.
3. Every inductive load (relay coil, servo) has flyback/decoupling protection.
4. Inputs that can float use pull-up resistors (internal or external).
5. The servo uses a separate 5 V rail (not the Arduino regulator) with a 100 µF capacitor.
6. The AC side of the relay is isolated from the MCU side by the module optocoupler.

---

## 2. Complete Netlist / Connection Table

### 2.1 Sensors

| Device pin | Connect to | Notes |
|---|---|---|
| DHT11 VCC | +5 V | 3.3–5 V OK |
| DHT11 GND | GND | Common ground |
| DHT11 DATA | Arduino D2 | 4.7 kΩ pull-up to +5 V |
| DHT11 NC | — | Leave unconnected |
| HC-SR501 VCC | +5 V | Allow 30–60 s warm-up |
| HC-SR501 GND | GND | |
| HC-SR501 OUT | Arduino D3 (INT1) | Logic HIGH on motion |
| LDR one leg | +5 V | Photoresistor |
| LDR other leg | Arduino A0 | Divider midpoint |
| 10 kΩ resistor | A0 ↔ GND | Forms divider with LDR |

### 2.2 Outputs

| Device pin | Connect to | Notes |
|---|---|---|
| Relay module VCC | +5 V | |
| Relay module GND | GND | |
| Relay module IN | Arduino D4 | **Active-low:** LOW = ON |
| Relay COM | Load supply | AC/DC side |
| Relay NO | Load | Switched output |
| Buzzer + | Arduino D5 | Active buzzer (or via NPN driver) |
| Buzzer − | GND | |
| Servo signal (orange/yellow) | Arduino D6 | 50 Hz PWM |
| Servo VCC (red) | External +5 V (≥1 A) | **Do not power from Uno 5 V pin under load** |
| Servo GND (brown) | External supply GND | Common with MCU GND |
| 100 µF capacitor | Servo +5 V ↔ GND | Decoupling near servo |
| LED anode (via 330 Ω) | Arduino D13 | Status LED |
| LED cathode | GND | |

### 2.3 Display and Inputs

| Device pin | Connect to | Notes |
|---|---|---|
| LCD backpack VCC | +5 V | |
| LCD backpack GND | GND | |
| LCD backpack SDA | Arduino A4 (SDA) | I2C data |
| LCD backpack SCL | Arduino A5 (SCL) | I2C clock |
| Button 1 (ARM) one side | Arduino D7 | Uses INPUT_PULLUP |
| Button 1 other side | GND | Press = LOW |
| Button 2 (DOOR) one side | Arduino D8 | Uses INPUT_PULLUP |
| Button 2 other side | GND | Press = LOW |
| HC-05 TX (optional) | Arduino D0 (RX) | Divider 5 V→3.3 V recommended |
| HC-05 RX (optional) | Arduino D1 (TX) | |

---

## 3. ASCII Schematic (logical)

```
                       +5 V
                        |
          +-------------+-------------+------------+------------+
          |             |             |            |            |
        DHT11        PIR VCC        LDR         10k*        LCD VCC
          |             |             |            |            |
        DATA-->D2     OUT-->D3      A0<--+        GND         SDA-->A4
        4k7 to        (INT1)            |                     SCL-->A5
        +5V                            GND
          |             |           (divider)
         GND           GND

   Arduino Uno / ATmega328P
   ------------------------
   D4  ----> Relay IN (active-low, module has opto + flyback)
   D5  ----> Buzzer (+)
   D6  ----> Servo SIGNAL     (servo powered by separate 5 V + 100uF)
   D7  <---- Button ARM  (internal pull-up, other side to GND)
   D8  <---- Button DOOR (internal pull-up, other side to GND)
   D13 ----> LED -> 330R -> GND
   D0/D1 <--> Serial / HC-05

   Relay contact side (isolated):
   COM ----> Supply
   NO  ----> Lamp/Load ----> Supply return
```

\* The 10 kΩ resistor is from A0 to GND; LDR is from +5 V to A0.

---

## 4. Key Sub-Circuits

### 4.1 LDR voltage divider (ADC input)

```
+5 V ---[ LDR ]---+--- A0 (ADC0)
                  |
                 [10 kΩ]
                  |
                 GND

V_A0 = 5 V * 10k / (R_LDR + 10k)
Bright: R_LDR small -> V_A0 high -> ADC ~800-1023
Dark:   R_LDR large -> V_A0 low  -> ADC ~100-400
```

Threshold used in firmware: `LDR_DARK_THRESHOLD = 400` (dark if ADC < 400).

### 4.2 Relay driver (active-low)

```
Arduino D4 ---> [opto-isolator] ---> [transistor] ---> Relay coil ---> +5 V
                                            |---|>|---+   (flyback diode)
Relay contacts: COM / NO switch the load circuit (electrically isolated).
```

Writing `LOW` to D4 energises the coil. Always treat the AC side as hazardous.

### 4.3 Servo power

Servo stall current can reach ~500 mA–1 A (MG995). Use an external 5 V supply rated
≥1 A, tie grounds together, and place a 100 µF electrolytic across the servo supply
near the connector to prevent brown-out resets of the ATmega.

### 4.4 DHT11 pull-up

A 4.7 kΩ resistor from DATA to VCC ensures a defined HIGH level during the sensor's
open-drain responses. Many breakout boards include this resistor already.

### 4.5 I2C pull-ups

Most PCF8574 LCD backpacks include 4.7 kΩ pull-ups on SDA/SCL. If your backpack does
not, add 4.7 kΩ from each line to +5 V.

---

## 5. Power Budget (estimate)

| Device | Typical current | Peak current |
|---|---|---|
| ATmega328P + Uno board | ~50 mA | ~100 mA |
| DHT11 | ~1 mA | 2.5 mA |
| HC-SR501 PIR | ~50 µA | 1 mA |
| LDR divider | ~0.5 mA | 0.5 mA |
| Relay coil | ~70 mA | ~120 mA |
| Buzzer | ~20 mA | 30 mA |
| LCD + backlight | ~50 mA | 80 mA |
| SG90 servo (idle / moving) | ~10 mA | ~250 mA |
| MG995 servo (stall) | ~10 mA | ~1000 mA |

**Total typical:** ~180 mA. **Total peak (MG995 stall):** >1 A.

Therefore the servo must not be powered from the Arduino's on-board 5 V regulator.
Use a separate 5 V / ≥1 A supply with common ground.

---

## 6. Construction and Safety Checklist

- [ ] Common ground between all modules and both supplies.
- [ ] Relay AC wiring done only under instructor supervision; cover exposed contacts.
- [ ] No MCU pin directly drives a mains load.
- [ ] Servo supply separated and decoupled.
- [ ] DHT11 has pull-up (external or on breakout).
- [ ] Buttons read LOW when pressed (INPUT_PULLUP).
- [ ] LCD address confirmed with an I2C scanner (0x27 or 0x3F).
- [ ] Fuse/current limit on the bench supply during first power-up.

---

## 7. Troubleshooting Guide

| Symptom | Likely cause | Fix |
|---|---|---|
| LCD shows blocks only | Wrong I2C address / contrast | Scan address; adjust contrast pot |
| DHT reads NaN | Missing pull-up or too-fast polling | Add 4.7 kΩ; poll ≥1 s |
| PIR never triggers | Warm-up or wrong edge | Wait 60 s; check `RISING`; verify OUT with LED |
| Relay chatters | Threshold near transition | Add hysteresis / small delay |
| Servo jitters / MCU resets | Insufficient servo supply | Separate supply + 100 µF cap |
| Button always pressed | Floating input | Confirm INPUT_PULLUP and wiring to GND |
