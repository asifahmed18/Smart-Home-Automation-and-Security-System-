# Simulation Notes — Tinkercad Circuits / Proteus

**Author:** Asif Ahmed | **Course:** CSE 331

The firmware can be validated in simulation before hardware assembly. Below are notes
for the two most common tools used in CSE 331 labs.

---

## 1. Tinkercad Circuits (browser-based, easiest)

1. Create a new **Circuits** project.
2. Add an **Arduino Uno R3**.
3. Add components:
   - DHT11 (search "DHT11") — connect VCC→5 V, GND→GND, DATA→D2 (add 4.7 kΩ to 5 V if not on the model).
   - PIR / motion sensor (or a push button as a motion substitute) → OUT to D3.
   - LDR + 10 kΩ resistor → divider to A0.
   - Relay module or a simple LED+330 Ω (as a relay indicator) → D4.
   - Buzzer → D5.
   - Servo → signal D6, power from 5 V (accept the simulation limitation).
   - 16x2 LCD + I2C backpack → SDA A4, SCL A5 (Tinkercad supports I2C LCD).
   - Two push buttons → D7 and D8 with `INPUT_PULLUP`.
4. Paste the contents of all files from `src/SmartHomeAutomation/` into the Tinkercad
   code editor (Tinkercad supports multiple tabs/files; create a tab per `.cpp`/`.h`).
5. Open the Serial Monitor and run the test table from `docs/Project_Report.md`.

**Tinkercad limitations:** the DHT11 model is approximate; servo current is not
modelled, and timing may differ from real hardware. Use it for logic verification only.

---

## 2. Proteus (more accurate hardware simulation)

1. Create a schematic with:
   - `ATMEGA328P` (or `ARDUINO UNO` if the Arduino library is installed).
   - `DHT11`, `LDR`, `MOTION SENSOR` / generic switch, `RELAY`, `SERVO`, `BUZZER`,
     `LM016L` (16x2 LCD) with `PCF8574` I2C backpack model.
2. Load the compiled `.hex` from Arduino IDE:
   - In Arduino IDE: **Sketch → Export Compiled Binary**.
   - In Proteus: double-click the MCU → **Program File** → select the `.hex`.
   - Set clock to **16 MHz**.
3. Use **Virtual Terminal** on the MCU RX/TX pins at 9600 baud for serial output.
4. Use interactive devices (switches, LDR with a lamp source) to exercise the inputs.

**Proteus tip:** attach a small virtual oscilloscope to D6 to observe the 50 Hz servo
PWM waveform and verify pulse width changes between 0° and 90°.

---

## 3. Recommended test order in simulation

1. Blink status LED (confirms clock and pin mapping).
2. LCD "Hello" (confirms I2C address and wiring).
3. DHT11 readings in serial monitor (confirms sensor protocol).
4. LDR → relay automation (confirms ADC threshold).
5. PIR button → alert when armed (confirms interrupt).
6. Servo lock/unlock via `U` and `L` (confirms PWM).
7. Full integration and test table from the report.

---

## 4. If the LCD does not respond

Run an I2C scanner sketch to find the real address. Common addresses are `0x27` and
`0x3F`. Change `LCD_ADDRESS` in `config.h` accordingly.
