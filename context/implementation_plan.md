# Implementation Plan: Smart Parking & Anti-Collision Assistant (v1 + v2 Roadmap)

**Target MCU:** STM32F411CEU6 (WeAct Black Pill, 25 MHz HSE → 96 MHz `HCLK`)  
**Source Spec:** [desc.txt](./desc.txt)  
**Firmware Folder:** [firmware/](../firmware/)

---

## 1. Phased Delivery Plan

### Version 1 — Thursday Milestone (Software-First, Then Wire & Test)
1. **Step 1: Create & Configure Project in STM32CubeMX** *(Done)* — Generated `firmware/` (`STM32CubeIDE` toolchain) for `STM32F411CEU6` with 96 MHz clock, `TIM1`, `TIM3`, `GPIO`, and `EXTI`.
2. **Step 2: Write & Compile Modular Firmware** *(Done — builds with 0 errors, 0 warnings)*
   - `hcsr04.c/.h` — 10 µs trigger + `TIM1` Input Capture echo measurement.
   - `buzzer.c/.h` — `TIM3` PWM variable-frequency tone driver.
   - `alert.c/.h` — Distance zones (Safe / Caution / Danger with hysteresis), LED + buzzer patterns, and `EXTI` Emergency Stop / Mute.
   - `servo.c/.h` — `TIM4_CH3` (`PB8`) 50 Hz PWM radar sweep (`20°..160°`) for the HC-SR04 stand (pauses on `ESTOP`). *(Temporary `demo/radar-servo` branch)*
   - `telemetry.c/.h` — Non-blocking USB CDC (`USB_OTG_FS` on `PA11`/`PA12`) streaming `RADAR,<ms>,<angle>,<dist_mm>,<zone>,<dir>,<estop>` at ~22 Hz and accepting PC commands (`PAUSE`, `RESUME`, `AUTO`, `AIM <deg>`, `PING`, `STATUS`).
   - `web_radar/` — Live-only HTML5 Canvas + Web Serial API radar scope (`start_radar.bat` / `start_radar.ps1` / `node web_radar/server.mjs`).
   - `main.c` — Non-blocking control loop (`HAL_GetTick()`).
3. **Step 3: Clean Git Baseline** *(Done)* — Added `.gitignore` (excludes `Debug/`, build outputs, IDE local settings) and committed v1 firmware on `main`.
4. **Step 4: Breadboard Wiring & Step-by-Step Verification** — Flash and verify LEDs/Button → Buzzer → HC-SR04 one by one.

### Version 2 — Post-Thursday Features (Modular for Teammates)
- **OLED Radar Display (`oled_ssd1306.c/.h`):** `0.96"` I²C SSD1306 on reserved `PB6` (`SCL`) / `PB7` (`SDA`).
- **Approach Speed Calculation:** Compute `Δdistance / Δt` to trigger early collision warnings.
- **Adaptive Threshold / Auto Reverse Light (`ADC`):** LDR or potentiometer on reserved `PA1` (`ADC1_IN1`).
- **PC Telemetry (`UART` / `USB CDC`):** Live distance/state streaming on reserved `PA9/PA10` (`USART1`) or `PA11/PA12` (`USB_OTG_FS`).

---

## 2. Hardware Pinout (v1 Active + v2 Reserved)

| Component | Signal | Black Pill Pin | CubeMX Mode | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| **HC-SR04** | `TRIG` | `PA5` | `GPIO_Output` (Push-Pull) | Sends 10 µs trigger pulse |
| **HC-SR04** | `ECHO` | `PA8` | `TIM1_CH1` (Input Capture) | Measures echo duration in µs without blocking CPU |
| **Passive Buzzer** | `+` | `PB0` | `TIM3_CH3` (PWM Gen.) | Separate timer from HC-SR04 so changing pitch (`ARR`) never breaks µs timing |
| **Green LED** | Anode (`+`) | `PB12` | `GPIO_Output` (Push-Pull) | Safe zone (> 50 cm) |
| **Yellow LED** | Anode (`+`) | `PB13` | `GPIO_Output` (Push-Pull) | Caution zone (20–50 cm) |
| **Red LED** | Anode (`+`) | `PB14` | `GPIO_Output` (Push-Pull) | Danger zone (< 20 cm) or Emergency Stop |
| **Push Button** | Pin 1 | `PB15` | `GPIO_EXTI15` (Falling Edge, Pull-Up) | Hardware interrupt Emergency Stop / Mute |
| **SG90 Servo (Demo)** | `PWM` | `PB8` | `TIM4_CH3` (50 Hz PWM) | Sweeps HC-SR04 radar stand (`20°..160°`), halts on `ESTOP` |
| **PC Radar Telemetry (Demo)** | `USB_DM` / `USB_DP` | `PA11` / `PA12` | `USB_OTG_FS` (Device CDC) | Virtual COM Port streaming live sweep telemetry over USB-C to `web_radar/` |
| **ST-Link V2** | `SWDIO` / `SWCLK` | `PA13` / `PA14` | `SYS_SW` | Programming & live debugging |
| *(v2 Reserved)* | `I2C1_SCL` / `SDA` | `PB6` / `PB7` | *(Leave free)* | Reserved for SSD1306 OLED |
| *(v2 Reserved)* | `ADC1_IN1` | `PA1` | *(Leave free)* | Reserved for LDR / Potentiometer |
| *(v2 Reserved)* | `USART1` | `PA9, PA10` | *(Leave free)* | Reserved for optional hardware UART |

---

## 3. Breadboard Wiring Guide (v1)

> **Detailed step-by-step guide (for Black Pill seated in rows `b` & `f`):** [wiring_guide.md](./wiring_guide.md)

1. **Ground Rail:** Black Pill `G` (GND) → breadboard blue `-` rail. Every component's ground connects here.
2. **HC-SR04 Ultrasonic Sensor:**
   - `VCC` → Black Pill `5V` pin (requires 5 V).
   - `GND` → `GND` rail.
   - `TRIG` → `PA5`.
   - `ECHO` → **1 kΩ + 2 kΩ voltage divider** to protect the 3.3 V MCU:
     - `ECHO` ── `[1 kΩ]` ── `PA8` ── `[2 kΩ]` ── `GND` (`V_out = 5 * 2 / (1 + 2) = 3.33 V`).
3. **3x LEDs (Green, Yellow, Red):**
   - Long leg (`+`) → `PB12` / `PB13` / `PB14` through a **220 Ω–330 Ω resistor** each.
   - Short leg (`-`) → `GND` rail.
4. **Tactile Push Button:**
   - One leg → `PB15`, diagonally opposite leg → `GND` (internal pull-up enabled → active-low on falling edge).
5. **Passive Buzzer:**
   - `+` leg → `PB0`, `-` leg → `GND`.
6. **ST-Link V2:**
   - Connect `3V3`, `GND`, `SWDIO`, `SWCLK` to the 4-pin header at the bottom of the Black Pill (`PA13`/`PA14`).

---

## 4. Clock & Timer Configuration (CubeMX Reference)

- **RCC:** `HSE = Crystal/Ceramic Resonator` (25 MHz), PLL Source = `HSE` (`/M = 25`, `*N = 192`, `/P = 2`, `/Q = 4`) → `HCLK = 96 MHz`, `APB1 Timers = 96 MHz`, `APB2 Timers = 96 MHz`.
- **TIM1 (HC-SR04 Input Capture + `delay_us`):**
  - Clock Source: Internal Clock (96 MHz)
  - `PSC = 95` → `f_counter = 96 MHz / (95 + 1) = 1 MHz` (**1 µs per tick**)
  - `ARR = 65535` (max 65.5 ms)
  - Channel 1: Input Capture direct mode, **Both Edges** (Rising + Falling) with `TIM1_CC_IRQn` enabled in NVIC.
- **TIM3 (Passive Buzzer PWM):**
  - Clock Source: Internal Clock (96 MHz)
  - `PSC = 95` → 1 MHz counter clock
  - Channel 3 (`PB0`): PWM Generation CH3, default `ARR = 499` (2 kHz), `CCR3 = 0` (silent initially).
- **GPIO / NVIC:**
  - `PB15` (`GPIO_EXTI15`): **Falling edge trigger**, Pull-up, `EXTI15_10_IRQn` enabled in NVIC.

---

## 5. GitHub Team & Fork Workflow

1. **Setup for teammates (fork & clone):**
   - Fork the repository on GitHub and clone your fork locally.
   - In **STM32CubeIDE**: **File → Open Projects from File System...** → select `firmware/STM32CubeIDE` (not the repo root) → **Finish**, then build (`Ctrl+B`).
2. **Branching & collaboration rules:**
   - Work on feature branches (`feat/oled`, `feat/adc`, `feat/uart`) and open Pull Requests against `main`.
   - Keep new features in separate driver files under `firmware/Core/Inc/` and `firmware/Core/Src/` (and link new `.c` files in `firmware/STM32CubeIDE/.project`).
   - Only edit inside `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */` blocks in CubeMX-generated files, and coordinate `.ioc` changes so only one person modifies `firmware.ioc` per PR.
