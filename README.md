# Smart Microwave Oven Simulation Using PIC16F877A, PICSimLab, MPLAB X, and XC8

> **Educational Disclaimer:** The heating-time calculation in this project is an **educational thermodynamic estimation model** ($E = m \cdot c \cdot \Delta T$ with a fixed efficiency factor). It is **not** a calibrated food-safety or commercial cooking-time prediction system. All hardware outputs are simulated safely using virtual LEDs and switches—no real magnetron or high-voltage circuitry is used.

---

## 1. Project Introduction

Traditional microwave ovens require users to guess a fixed cooking duration. This project simulates a **Smart Microwave Oven** powered by a **PIC16F877A** microcontroller running at **8 MHz** on the **PICSimLab PICGenios** development board. Instead of relying on a static lookup table of cooking times, the firmware dynamically estimates the required heating duration from food category, mass, initial condition, target temperature, and selected microwave power level.

## 2. Problem Statement

Manual time-based microwave operation often leads to underheated or overheated food because users must mentally account for food mass, starting temperature (frozen vs. refrigerated vs. room temperature), water content, and oven wattage. A microcontroller-based controller that computes heating duration from physical parameters and enforces safety interlocks (such as door-open shutdown) solves this problem in a structured, user-friendly way.

## 3. Objectives

1. Accept food parameters via a simulated 3x4 matrix keypad and 16x2 character LCD.
2. Estimate heating duration dynamically using an integer-arithmetic energy model.
3. Control a simulated magnetron indicator (LED/Relay 1) and completion buzzer.
4. Implement an accurate hardware Timer1-based 1-second countdown with pause, resume, and stop/reset.
5. Enforce strict safety interlocks: door-open immediate shutdown, input range validation, and prevention of heating without valid parameters.
6. Structure the firmware as a clean, modular 10-state Finite State Machine (FSM) compatible with MPLAB X and XC8.

---

## 4. Hardware and Software Requirements

### Hardware (Simulated in PICSimLab)
- **Board:** PICSimLab **PICGenios**
- **Microcontroller:** **PIC16F877A** (8 MHz HS crystal oscillator)
- **Display:** 16x2 HD44780 Character LCD (8-bit parallel mode)
- **Input:** Built-in 3x4 Matrix Keypad (`0`–`9`, `*`, `#`)
- **Door Interlock:** Virtual Toggle Switch on `RC2` (`1` = Door Open, `0` = Door Closed)
- **Simulated Magnetron:** Relay 1 / LED on `RC0` (`1` = ON, `0` = OFF)
- **Status Indicator:** Relay 2 / LED on `RE0`
- **Alert Buzzer:** Piezo Buzzer on `RC1`

### Software
- **IDE:** MPLAB X IDE
- **Compiler:** Microchip XC8 C Compiler (C99 mode)
- **Simulator:** PICSimLab
- **Host Unit Testing (Optional):** GCC (`MinGW` / `gcc -DUNIT_TEST`)

---

## 5. System Architecture & Block Diagram

```text
+-----------------------------------------------------------------------+
|                       PIC16F877A @ 8 MHz (PICGenios)                  |
|                                                                       |
|  +-----------------+      +------------------+      +--------------+  |
|  | 3x4 Keypad      |----->|                  |----->| 16x2 LCD     |  |
|  | (RB0-2, RD0-3)  |      |   Finite State   |      | (RE1,RE2,RD) |  |
|  +-----------------+      |     Machine      |      +--------------+  |
|                           |   (microwave.c)  |                        |
|  +-----------------+      |                  |      +--------------+  |
|  | Door Switch     |----->|  - Validation    |----->| Magnetron    |  |
|  | (RC2)           |      |  - Energy Algo   |      | LED (RC0)    |  |
|  +-----------------+      |  - Safety Logic  |      +--------------+  |
|                           |                  |                        |
|  +-----------------+      |                  |      +--------------+  |
|  | Timer1 ISR      |----->|                  |----->| Buzzer (RC1) |  |
|  | (10 ms / 1 s)   |      +------------------+      +--------------+  |
+-----------------------------------------------------------------------+
```

### Firmware Flowchart

```text
  [Power On / Reset]
          |
          v
    (STATE_IDLE) <--- Press * (Reset) ------------------------+
          |                                                   |
      Press #                                                 |
          v                                                   |
  (STATE_FOOD_SELECTION) --> (STATE_PARAMETER_INPUT)          |
                                 |   - Weight (50-2000g)      |
                                 |   - Condition (1-3)        |
                                 |   - Target Temp (30-100C)  |
                                 |   - Power (1-3)            |
                                 v                            |
                       (STATE_CALCULATING_TIME)               |
                          |               |                   |
                       Invalid          Valid                 |
                          v               v                   |
                    (STATE_ERROR)   (STATE_READY)             |
                                          |                   |
                                      Press #                 |
                                          v                   |
  [ANY STATE] --(Door Open)--> (STATE_DOOR_OPEN)              |
                                    |                         |
                                (Door Closed)                 |
                                    v                         |
    (STATE_PAUSED) <---------- (STATE_HEATING)                |
       |      |                 |           |                 |
   Press #  Press *         Press *     Timer == 0            |
       |      |                 |           v                 |
       +----->+---------------->+     (STATE_COMPLETED) ------+
```

---

## 6. Algorithm Explanation & Heating-Time Calculation

The firmware estimates heating time in `heating_algorithm.c` using the thermodynamic energy equation:

$$E = m \times c \times \Delta T$$

$$\Delta T = T_{\text{target}} - T_{\text{initial}}$$

$$P_{\text{effective}} = P_{\text{rated}} \times \eta$$

$$t_{\text{seconds}} = \frac{E}{P_{\text{effective}}}$$

### Constants & Design Choices
- **Efficiency Factor ($\eta$):** `65%` (`EFFICIENCY_PERCENT = 65`) to model cavity losses and imperfect energy coupling.
- **Specific Heat Capacity ($c$)** stored as fixed-point `c_x100` in $0.01\text{ J/(g}\cdot^\circ\text{C)}$:
  - `Vegetables`: `3.80` (`380`)
  - `Rice`: `2.80` (`280`)
  - `Meat`: `3.20` (`320`)
  - `Milk`: `3.90` (`390`)
  - `Other`: `3.00` (`300`)
- **Initial Temperatures ($T_{\text{initial}}$):**
  - `Frozen`: `-18 °C`
  - `Refrigerated`: `4 °C`
  - `Room temperature`: `25 °C`
- **Rated Power Levels ($P_{\text{rated}}$):**
  - `Low`: `300 W` ($P_{\text{eff}} = 195\text{ W}$)
  - `Medium`: `600 W` ($P_{\text{eff}} = 390\text{ W}$)
  - `High`: `900 W` ($P_{\text{eff}} = 585\text{ W}$)
- **Integer Arithmetic (No Float Overhead):**
  $$t = \frac{m \times c_{\times 100} \times \Delta T + (P_{\text{rated}} \times 65) / 2}{P_{\text{rated}} \times 65}$$
  Worst-case numerator: $2000 \times 390 \times 118 = 92{,}040{,}000$, which fits safely inside `uint32_t` (max $4.29 \times 10^9$).
- **Clamping & Validation:**
  - Weight: `50 g` to `2000 g`
  - Target Temperature: `30 °C` to `100 °C` (and strictly greater than $T_{\text{initial}}$)
  - Heating Time Limits: `10 s` minimum, `1800 s` (30 min) maximum.

---

## 7. Firmware Module Descriptions

| File | Responsibility |
|---|---|
| `config.h` | PIC16F877A configuration bits (`HS` 8 MHz, `WDTE=OFF`, `LVP=OFF`), pin macros, and safety limits. |
| `lcd.c` / `lcd.h` | 8-bit HD44780 16x2 LCD driver using `PORTD`, `RE2` (RS), and `RE1` (EN). |
| `keypad.c` / `keypad.h` | Non-blocking debounced 3x4 matrix keypad scanner (`RB0`–`RB2` cols, `RD0`–`RD3` rows) that safely restores `TRISD` for LCD writes. |
| `timer.c` / `timer.h` | Hardware Timer1 configured for exact 10 ms interrupts (`TMR1 = 0xF63C` at 1:8 prescaler) and 1-second countdown management. |
| `input_validation.c` / `.h` | Parameter enums, structs, and range validation for weight, temperature, category, condition, and power. |
| `heating_algorithm.c` / `.h` | Integer-arithmetic energy model, lookup tables, and time clamping. |
| `microwave.c` / `microwave.h` | 10-state FSM (`IDLE` through `ERROR`), door-open safety interlock, buzzer timing, and LCD screen rendering. |
| `main.c` | System I/O initialization (`ADCON1 = 0x06` for digital `PORTE`), ISR vector, and 10 ms main loop. |

---

## 8. PIC16F877A Pin-Mapping Table (PICGenios)

| Component | PIC Pin | Function |
|---|---|---|
| LCD RS | `RE2` | Register Select (0 = Command, 1 = Data) |
| LCD EN | `RE1` | Enable strobe |
| LCD Data (D0–D7) | `RD0`–`RD7` | 8-bit parallel LCD data bus |
| Keypad Columns | `RB0`–`RB2` | Active-LOW column scan outputs |
| Keypad Rows | `RD0`–`RD3` | Row inputs (multiplexed with LCD bus, external pull-ups on PICGenios) |
| Magnetron Indicator LED | `RC0` | Simulated magnetron output (PICGenios Relay 1 / LED) |
| Door Interlock Switch | `RC2` | Safety interlock (`1` = Door Open, `0` = Door Closed) |
| Alert / Completion Buzzer | `RC1` | Piezo buzzer on PICGenios |
| Status Indicator LED | `RE0` | Secondary heating/status indicator (PICGenios Relay 2 / LED) |

---

## 9. PICSimLab Hardware Configuration & Simulation Guide

1. **Select Board:** Open PICSimLab and choose **Board -> PICGenios**.
2. **Select Microcontroller:** Choose **Microcontroller -> PIC16F877A**.
3. **Set Clock Frequency:** Set **Clock** to **8 MHz**.
4. **LCD Configuration:** PICGenios includes a built-in 16x2 HD44780 LCD connected to `PORTD` (`D0`–`D7`), `RE2` (`RS`), and `RE1` (`EN`). Ensure the LCD DIP switch/jumper on the board is enabled.
5. **Keypad Configuration:** PICGenios includes a built-in 3x4 keypad (`1`–`9`, `*`, `0`, `#`) wired to `RB0`–`RB2` and `RD0`–`RD3`.
6. **Magnetron Indicator:** Observe **Relay 1 / RC0 LED** on PICGenios (lights up when heating is active).
7. **Door Sensor Switch:** Open **Modules -> Spare Parts** in PICSimLab, add a **Switch** (toggle switch), and connect it to pin **`RC2`** (active HIGH = Door Open; keep LOW/0 for Door Closed).
8. **Load HEX File:** Click **File -> Load Hex** and select the compiled `.hex` file from `Smart_Microwave/MPLAB_Project/dist/default/production/`.
9. **Run Simulation:** Ensure `RC2` is LOW (door closed), press `#` on the keypad to begin, enter parameters, and test heating, pause (`*`), resume (`#`), stop (`#` while heating), and door-open (`RC2` HIGH).

---

## 10. Build and Compilation Procedure (MPLAB X + XC8)

1. Open **MPLAB X IDE**.
2. Select **File -> Open Project** and choose `Smart_Microwave/MPLAB_Project`.
3. Verify project properties:
   - **Device:** `PIC16F877A`
   - **Compiler Toolchain:** `XC8` (C99 standard)
4. Click **Production -> Build Main Project** (or press `F11`).
5. The compiled `.hex` file will be generated at:
   `Smart_Microwave/MPLAB_Project/dist/default/production/MPLAB_Project.production.hex`

### Troubleshooting
- **LCD displays nothing:** Verify `ADCON1 = 0x06` is executed in `main.c` (otherwise `RE1`/`RE2` remain analog inputs) and the PICGenios LCD switch is ON.
- **Keypad unresponsive:** Ensure `TRISD` is restored to `0x00` after scanning and PICSimLab clock is set to `8 MHz`.

---

## 11. Testing Procedures & Test Report

### Execution Environment Note
- **Host-Side Logic Verification:** Executed using GCC (`gcc -DUNIT_TEST -Wall -Wextra -Werror -std=c99`) via `Smart_Microwave/tests/test_microwave.c`, testing the real `input_validation.c`, `heating_algorithm.c`, `timer.c`, and `microwave.c` modules with mocked LCD/GPIO drivers. **All 12 tests passed.**
- **Target XC8 Compilation & PICSimLab Simulation:** **Not executed** in this environment because MPLAB X IDE, XC8, and PICSimLab are not installed on this host machine.

### Test Case Matrix

| Test | Scenario | Input Parameters | Expected Output | Observed (Host GCC) | Result |
|---|---|---|---|---|---|
| 1 | Room-temp heating | Milk (4), 250g, Room (25°C), Target 60°C, High (900W) | Calculated `58 s`, `STATE_READY` | `58 s`, `STATE_READY` | **PASS** (Host) |
| 2 | Refrigerated heating | Milk (4), 250g, Refrig (4°C), Target 60°C, High (900W) | Calculated `93 s` (> Test 1) | `93 s` | **PASS** (Host) |
| 3 | Frozen heating | Milk (4), 250g, Frozen (-18°C), Target 60°C, High (900W) | Calculated `130 s` (> Test 2) | `130 s` | **PASS** (Host) |
| 4 | Different weights | Vegetables (1), 200g vs 500g, Room->75°C, High | 500g time > 200g time | `65 s` vs `162 s` | **PASS** (Host) |
| 5 | Different power levels | Rice (2), 300g, Room->70°C, Low/Med/High | Low > Med > High | `194 s` / `97 s` / `65 s` | **PASS** (Host) |
| 6 | Invalid weight | Weight = `10 g` and `3000 g` | `STATE_ERROR`, `"Invalid Weight!"`, magnetron OFF | `STATE_ERROR`, magnetron OFF | **PASS** (Host) |
| 7 | Invalid temperature | Room (25°C), Target = `20 °C` and `120 °C` | `STATE_ERROR`, `"Invalid Temp!"`, magnetron OFF | `STATE_ERROR`, magnetron OFF | **PASS** (Host) |
| 8 | Pause & resume | Start heating -> `*` (Pause) -> `#` (Resume) | Magnetron OFF on pause, ON on resume | Verified | **PASS** (Host) |
| 9 | Stop & reset | During `STATE_HEATING`, press `#` | Magnetron OFF, timer 0, `STATE_IDLE` | Verified | **PASS** (Host) |
| 10 | Door opened during heating | `door_open = true` during `STATE_HEATING`, then `false` | Immediate magnetron OFF -> `STATE_DOOR_OPEN` -> `STATE_PAUSED` on close | Verified | **PASS** (Host) |
| 11 | Heating completion | Countdown reaches `0` | Magnetron OFF, `STATE_COMPLETED`, `"Heating Complete"` | Verified | **PASS** (Host) |
| 12 | Start without valid params | Call `microwave_start_heating()` from `STATE_IDLE` | Blocked (`false`), `STATE_ERROR`, magnetron OFF | Verified | **PASS** (Host) |

---

## 12. Results, Limitations, and Future Enhancements

### Limitations
- Does not model latent heat of fusion for frozen foods ($0^\circ\text{C}$ ice-to-water phase change) or container thermal mass.
- Assumes uniform microwave absorption regardless of food geometry.
- XC8 `.hex` generation and PICSimLab visual verification remain to be run on a workstation with MPLAB X + PICSimLab installed.

### Future Enhancements
- Add latent heat of fusion ($334\text{ J/g}$ scaled by water fraction) for frozen foods.
- Add an LM35/DS18B20 temperature sensor feedback loop on `RA0` (ADC).
- Support user-selectable preset memory slots in PIC16F877A internal EEPROM.
