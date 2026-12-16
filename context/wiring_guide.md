# Step 4: Breadboard Wiring & Bring-Up Guide (STM32F411 Black Pill — Rows `b` & `f`)

> [!CAUTION]
> **Always unplug USB-C and ST-Link V2 before plugging or moving wires on your breadboard.** Check `5V` and `GND` wires twice before powering on.

> [!NOTE]
> **Why rows `b` & `f` instead of `e` & `f`?**
> The STM32F411 Black Pill is **0.6" (6 holes) wide**, whereas `e` to `f` is only 0.3" wide. Seat your Black Pill in **row `b` (left header)** and **row `f` (right header)**:
> - **Left side (pins in row `b`):** rows `c, d, e` are hidden underneath the STM32 board, so use **row `a` ONLY** (1 open hole per pin).
> - **Right side (pins in row `f`):** rows **`g, h, i, j`** are all open (4 open holes per pin).

---

## 1. How Your 400-Point Breadboard Works (With Black Pill in `b` & `f`)

A standard 400-point breadboard has **30 numbered columns (`1–30`)** and **10 lettered rows (`a–e` and `f–j`)**:

```text
  Top (+) Red Rail     : [ o-o-o-o-o  o-o-o-o-o ... ]  (All connected HORIZONTALLY)
  Top (-) Blue Rail    : [ o-o-o-o-o  o-o-o-o-o ... ]  <-- Bridge to Bottom (-) Rail so both are GND!

         Col 1 ... Col 20 (Black Pill) | Col 21 ... Col 30 (Free Space)
  a  [    o  (OPEN - use for left pins)|   o       o ...  ]
  b  [   [X] <-- Black Pill LEFT pins  |   o       o ...  ]  <-- Columns 1..30: a-e connected VERTICALLY
  c  [    .  (covered under STM32 PCB) |   o       o ...  ]
  d  [    .  (covered under STM32 PCB) |   o       o ...  ]
  e  [    .  (covered under STM32 PCB) |   o       o ...  ]
  ================ CENTER GAP (RAVINE) ========================  <-- NO connection crosses this gap!
  f  [   [X] <-- Black Pill RIGHT pins |   o       o ...  ]
  g  [    o  (OPEN)                    |   o       o ...  ]  <-- Columns 1..30: f-j connected VERTICALLY
  h  [    o  (OPEN)                    |   o       o ...  ]
  i  [    o  (OPEN)                    |   o       o ...  ]
  j  [    o  (OPEN)                    |   o       o ...  ]

  Bottom (-) Blue Rail : [ o-o-o-o-o  o-o-o-o-o ... ]  <-- Primary GND Rail
  Bottom (+) Red Rail  : [ o-o-o-o-o  o-o-o-o-o ... ]
```

**Three Critical Rules for This Placement:**
1. **Left header (`row b`):** Only **`row a`** is reachable. Never try to force wires underneath the board into `c, d, e`.
2. **One hole per left pin is plenty:** Every left-side signal we need (`B12`, `B13`, `B14`, `B15`, `A8`) only needs **1 jumper wire** in `row a`, routed out to free columns (e.g., Columns `21–30`) where all 5 holes (`a–e` and `f–j`) are open.
3. **Top vs. Bottom Blue `(-)` Rails:** On a 400-point breadboard, the **top** blue `(-)` rail and **bottom** blue `(-)` rail are **separate** unless you connect them with a jumper wire (we do that in Step A).

---

## 2. Black Pill Pin Map (`row b` & `row f`, USB-C Facing UP)

Orient your **STM32F411 Black Pill** with the **USB-C port facing UP** (toward Column `1`):
- Left pins sit in **row `b`** → plug wires into **row `a`**.
- Right pins sit in **row `f`** → plug wires into **rows `g`, `h`, `i`, or `j`**.

*(Quick check: read the printed letters on your breadboard. Whichever header sits in `b` uses `a`; whichever header sits in `f` uses `g–j`.)*

```text
                       [ USB-C PORT ]
         Left Side (in row b)          Right Side (in row f)
        -> Use row 'a' ONLY!          -> Use rows 'g, h, i, j'!
       +-----------------------------------------------------------+
   1   |  B12  (Green LED +)     [a]  |  [g-j]  5V  (HC-SR04 VCC)  |  1
   2   |  B13  (Yellow LED +)    [a]  |  [g-j]  G   (to GND rail)  |  2
   3   |  B14  (Red LED +)       [a]  |  [g-j]  3V3                |  3
   4   |  B15  (ESTOP Button)    [a]  |  [g-j]  B10                |  4
   5   |  A8   (HC-SR04 ECHO*)   [a]  |  [g-j]  B2                 |  5
   6   |  A9                     [a]  |  [g-j]  B1                 |  6
   7   |  A10                    [a]  |  [g-j]  B0  (Buzzer +)     |  7
   8   |  A11                    [a]  |  [g-j]  A7                 |  8
   9   |  A12                    [a]  |  [g-j]  A6                 |  9
  10   |  A15                    [a]  |  [g-j]  A5  (HC-SR04 TRIG) | 10
  11   |  B3                     [a]  |  [g-j]  A4                 | 11
  12   |  B4                     [a]  |  [g-j]  A3                 | 12
  13   |  B5                     [a]  |  [g-j]  A2                 | 13
  14   |  B6   (v2 OLED SCL)     [a]  |  [g-j]  A1  (v2 ADC)       | 14
  15   |  B7   (v2 OLED SDA)     [a]  |  [g-j]  A0                 | 15
  16   |  B8                     [a]  |  [g-j]  R   (NRST)         | 16
  17   |  B9                     [a]  |  [g-j]  C15                | 17
  18   |  5V                     [a]  |  [g-j]  C14                | 18
  19   |  G                      [a]  |  [g-j]  C13                | 19
  20   |  3V3                    [a]  |  [g-j]  VB                 | 20
       +-----------------------------------------------------------+
             [ 3V3 | DIO | SCK | GND ]   <-- Bottom 4-pin SWD header

  * A8 receives 3.33 V from the 1 kΩ + 2 kΩ voltage divider (never 5 V directly!).
```

> [!TIP]
> **Using the right side (`g–j`) for power:** Pull **`5V`** (Pin 1) and **`G`** (Pin 2) from the **top-right header (`rows g–j`)** instead of the cramped bottom-left `row a`. Both sides share the exact same `5V` and `G` rails on the Black Pill PCB.

---

## 3. Component-by-Component Wiring Instructions

The example columns below assume your Black Pill occupies **Columns `1–20`**, leaving **Columns `21–30`** free at the bottom. *(If your Black Pill starts at Column `2` or is centered, shift into any free columns outside the board—the pin rows `a` and `g–j` stay the same.)*

### Step A: Common Ground (`GND` Rails)
Every component needs the same `0 V` reference:
1. Run a jumper wire from **top-right `G` (Pin 2, plug into `row g`, `h`, `i`, or `j`)** to the **bottom blue `(-)` rail** (next to `row j`). *(If your breadboard splits the blue rail in the middle around Column 15, plug `G` on the same side as your LEDs/components or bridge across the break.)*
2. Run **1 short jumper wire** connecting the **bottom blue `(-)` rail** to the **top blue `(-)` rail** (next to `row a`). Now **both** blue rails are `GND`.

---

### Step B: The 3 LEDs (Green, Yellow, Red)
- **Long leg** = Anode (`+`) | **Short leg** (flat side of rim) = Cathode (`-`).
- **Resistor:** **180 Ω–330 Ω** per LED *(a **1 kΩ** resistor also works safely—just slightly dimmer)*.
- Because `B12`, `B13`, `B14` sit right next to each other with only `row a` open, use **3 jumper wires** to bring them out to open columns (e.g., **Columns `28, 29, 30`**—far from the bottom SWD header):

1. **Green LED (Col 28):**
   - Jumper wire: **`B12` (`row a`, left Pin 1)** → **`28a`**
   - **180–330 Ω resistor:** **`28e`** across center gap → **`28f`**
   - **Green LED:** Long leg (`+`) → **`28g`**, Short leg (`-`) → **bottom blue `(-)` rail**
2. **Yellow LED (Col 29):**
   - Jumper wire: **`B13` (`row a`, left Pin 2)** → **`29a`**
   - **180–330 Ω resistor:** **`29e`** across center gap → **`29f`**
   - **Yellow LED:** Long leg (`+`) → **`29i`** *(staggered so LED rims don't bump)*, Short leg (`-`) → **bottom blue `(-)` rail**
3. **Red LED (Col 30):**
   - Jumper wire: **`B14` (`row a`, left Pin 3)** → **`30a`**
   - **180–330 Ω resistor:** **`30e`** across center gap → **`30f`**
   - **Red LED:** Long leg (`+`) → **`30g`**, Short leg (`-`) → **bottom blue `(-)` rail**

*(If an LED's short leg is trimmed too short to reach the bottom blue `(-)` rail, plug it into an empty column's `f–j` strip and add a short jumper to the blue `(-)` rail.)*

```text
  Black Pill Pin (row a: B12 / B13 / B14)
        | (jumper wire to Col 28 / 29 / 30 row a)
   [180-330 Ω]  (bridges center gap: e ---> f)
        |
      ( + ) Long leg (in g or i)
      [LED]
      ( - ) Short leg (flat side)
        |
   Bottom Blue (-) Rail
```

---

### Step C: 2-Leg Push Button (Emergency Stop)
Using a **2-leg push button** avoids stretching pins across the `e–f` gap and eliminates any risk of wiring internally bridged pins together.

Plug the 2-leg button into **two separate empty columns on the `a–e` side**—for example **`25c` and `27c`** *(or **`25c` and `26c`** if its legs are 1 hole apart; just ensure the two legs sit in **different columns**, never the same column)*:
1. Jumper wire from Leg 1's column (**`25a`**) → **`B15` (`row a`, left Pin 4)**.
2. Jumper wire from Leg 2's column (**`27a`** or **`26a`**) → **top blue `(-)` rail** *(already bridged to the bottom `(-)` rail in Step A)*.

*(No external resistor needed—internal pull-up is enabled in software, so `PB15` reads `3.3 V` until pressed, then drops to `0 V`. If you use a 4-leg tactile button instead, bridge two diagonally opposite pins across an unused spot of the center gap.)*

---

### Step D: 2-Pin Passive Buzzer
For a **2-pin bare passive buzzer** (cylinder with `+` on top):
1. Plug it into two free holes on the `g–j` side matching its pin spacing (e.g., **`21i`** and **`24i`**, or **`21i`** and **`23i`** if narrower—kept in `g–j` so rows `c–e` stay clear for the SWD header plugs).
2. Jumper from buzzer **`+`** column (pin under the `+` mark / longer leg, e.g. **`21j`**) → **`B0` (`row g`, `h`, `i`, or `j`, right Pin 7)**.
3. Jumper from buzzer **`-`** column (e.g. **`24j`**) → **bottom blue `(-)` rail**.

*(Do NOT plug the buzzer directly over `B0` and `A5` on the Black Pill header—`A5` is 3 pins down from `B0` and is used for `TRIG`! If you use a 3-pin buzzer module instead: `VCC` → `3V3`, `GND` → `GND` rail, `SIG`/`I/O` → `B0`.)*

---

### Step E: HC-SR04 Ultrasonic Sensor + Voltage Divider (`1 kΩ` & `2 kΩ`)

> [!WARNING]
> **Why we use the `1 kΩ + 2 kΩ` resistors on `ECHO`:**
> The HC-SR04 needs **5 V** power, so its `ECHO` pin outputs a **5 V** pulse. The STM32 runs on **3.3 V** logic. Two resistors form a voltage divider that scales 5 V down to a safe $5 \times \frac{2\text{ k}\Omega}{1\text{ k}\Omega + 2\text{ k}\Omega} = 3.33\text{ V}$. *(If `2 kΩ` isn't available, `1 kΩ + 2.2 kΩ` gives `3.44 V` or `4.7 kΩ + 10 kΩ` gives `3.40 V`.)*

```mermaid
flowchart LR
    ECHO["HC-SR04 ECHO (5V)"] --> R1["1 kΩ Resistor"]
    R1 --> NODE["Divider Node (3.33V)"]
    NODE --> PA8["Black Pill A8 (row a, Pin 5)"]
    NODE --> R2["2 kΩ Resistor"]
    R2 --> GND["Top Blue (-) Rail (0V)"]
```

**Exact wiring (using Male-to-Female jumpers from the HC-SR04, or plug the sensor into 4 empty breadboard columns if you only have Male-to-Male wires):**
1. **HC-SR04 `VCC`** → **`5V` (`row g`, `h`, `i`, or `j`, right Pin 1)** *(must be 5 V, not 3.3 V)*.
2. **HC-SR04 `GND`** → **blue `(-)` GND rail**.
3. **HC-SR04 `TRIG`** → **`A5` (`row g`, `h`, `i`, or `j`, right Pin 10)**.
4. **HC-SR04 `ECHO`** → build the voltage divider flat in **`a–c`** of Columns **`21` & `23`** *(totally isolated from the buzzer on `g–j` by the center gap)*:
   - Plug HC-SR04 **`ECHO`** jumper into **`21a`**.
   - Plug **`1 kΩ`** resistor from **`21b`** to **`23b`**.
   - Plug **`2 kΩ`** resistor from **`23a`** to the **top blue `(-)` GND rail**.
   - Plug a Male-to-Male jumper from **`23c`** to **`A8` (`row a`, left Pin 5)**.

*(Double-check resistor color bands before plugging: **1 kΩ** = Brown-Black-Red [4-band] or Brown-Black-Black-Brown [5-band]; **2 kΩ** = Red-Black-Red [4-band] or Red-Black-Black-Brown [5-band].)*

---

### Step F: Connecting the ST-Link V2 Programmer (3 Wires + USB-C)
Connect Female-to-Female jumpers from your ST-Link V2 pins to the **4-pin horizontal SWD header at the bottom edge** of the Black Pill:

| ST-Link V2 Pin | Black Pill Bottom Header | Note |
| :--- | :--- | :--- |
| **`GND`** | **`GND`** | Required |
| **`SWDIO`** | **`DIO`** | Required (`PA13`) |
| **`SWCLK`** | **`SCK`** | Required (`PA14`) |
| **`3.3V`** | **`3V3`** | **Leave disconnected when Black Pill USB-C is plugged in** |

> [!TIP]
> **Powering the board:** Plug the **USB-C cable** into your PC to power the Black Pill and supply **5 V** to the HC-SR04, and plug the **ST-Link V2** (`GND`, `DIO`, `SCK`) into another USB port for flashing/debugging. Leaving ST-Link's `3.3V` disconnected prevents two 3.3 V regulators from fighting.

---

### Quick Visual Map of Columns `21–30` (When Black Pill Is in `1–20`)

| Columns | Top Half (`a–e`) | Bottom Half (`f–j`) |
| :--- | :--- | :--- |
| **`21–23`** | Voltage Divider (`21a` ECHO, `1k` `21b–23b`, `2k` `23a–top(-)`, `23c→A8[a]`) | 2-Pin Buzzer (`+` `21i→B0[g–j]`, `-` `24i→bot(-)`) *(Cols `21–24`)* |
| **`24`** | *(Free; keep `c–e` clear for ST-Link SWD plugs)* | *(Buzzer `-` leg if 3-space pitch)* |
| **`25–27`** | **2-Leg Push Button** (`25c` & `27c`, `25a→B15[a]`, `27a→top(-)`) | *(Free)* |
| **`28, 29, 30`** | LED jumpers (`B12/B13/B14[a] → 28a/29a/30a`), `180–330Ω` (`e→f`) | LED `+` (`28g, 29i, 30g`), LED `-` → bottom `(-)` rail |

---

## 4. Safe Incremental Bring-Up & Testing

### Test 1: Visual Inspection & LED/Button Test
1. Double-check:
   - Press the Black Pill headers firmly into the breadboard so no pins are loose.
   - No wires are pushed underneath the Black Pill into `c, d, e` of Columns `1–20`.
   - `5V` only goes to HC-SR04 `VCC` (nowhere near `3V3` or `GND`).
   - Top and bottom blue `(-)` rails are bridged together.
   - Every LED has a resistor and its **long leg** connects to the resistor (`28g / 29i / 30g`), short leg to `GND`.
   - `1 kΩ` goes `ECHO → A8` and `2 kΩ` goes `A8 → GND` (don't swap them—swapping gives `1.67 V`, which won't read HIGH reliably).
2. Plug in **USB-C** and **ST-Link V2**. Your Black Pill's red `PWR` LED should light up.
3. Open **STM32CubeIDE** → **File → Open Projects from File System...** → choose `firmware/STM32CubeIDE`:
   - **First launch on a new PC** *(since `.launch` files are gitignored)*: select **`firmware`** in **C/C++ Projects** → right-click → **Debug As** (or **Run As**) → **`STM32 C/C++ Application`**, confirm **`ST-LINK (ST-LINK GDB server)`**, **`SWD`**, and **`Software system reset`**, then click **OK**. After that, the toolbar **Run** / **Debug** buttons work directly.
   - If the LEDs don't start right after **Run**, press the Black Pill's onboard **`NRST`** reset button once (or unplug/replug USB-C).
4. **Expected result:**
   - **Green LED** lights up (`SAFE` zone).
   - Press the **Push Button** once → **Red LED blinks every 200 ms** (`ESTOP` locked!). Press again → returns to normal.

### Test 2: Full System Test (HC-SR04 + LEDs + Buzzer)
Point the HC-SR04 at open space, then slowly move your hand closer to it:
1. **≥ 50 cm (open space):** **Green LED ON**, buzzer silent.
2. **20 cm – 50 cm:** **Yellow LED ON**, buzzer beeps faster as your hand gets closer (`1200 Hz`, period scales from `600 ms` down to `220 ms`).
3. **10 cm – 20 cm:** **Red LED ON**, fast high-pitch warning beeps (`2400 Hz`, `70 ms` ON / `140 ms` period).
4. **< 10 cm:** **Red LED ON**, **continuous** `2400 Hz` alarm tone.
5. **Press ESTOP button** while in Caution/Danger → **buzzer silences immediately** and **Red LED blinks** until pressed again.

### Bonus: Watch Live Distance in STM32CubeIDE Debugger
1. Click the **Debug (bug)** icon, then **Resume (`F8`)**.
2. Open the **Live Expressions** tab and add:
   - `g_distance_mm` (live filtered distance in millimeters)
   - `g_alert_zone` (`0` = SAFE, `1` = CAUTION, `2` = DANGER, `3` = ESTOP)
   - `g_servo_angle_deg` (current servo sweep angle `20..160`)

---

## 5. Demo Branch Add-On: SG90 Servo Sweep + Live Web Radar (`demo/radar-servo`)

### Step G: Wire the SG90 Servo (`PB8` / `TIM4_CH3`)
1. **Signal (`Orange` / `Yellow` wire)** → **`B8` (`row a`, left Pin 16)**.
2. **Power (`Red` wire)** → **`5V` rail** (or an external 5 V supply with its `-` connected to the common `GND` rail if your USB port browns out when the servo moves).
3. **Ground (`Brown` / `Black` wire)** → **blue `(-)` `GND` rail**.
4. Mount the **HC-SR04** on top of the SG90 horn with enough slack on its 4 jumper wires so it can sweep `20°..160°` without pulling loose.

### Step H: Run the Live Web Radar
No extra USB-UART adapter is needed — the firmware streams over the Black Pill's built-in **USB-C port** (`PA11`/`PA12` Virtual COM Port) at `115200` baud:
1. Make sure the Black Pill is connected to your PC with a **data-capable USB-C cable** and flashed with the latest `demo/radar-servo` firmware.
2. Launch the web radar from the repository root (`node web_radar/server.mjs`, `start_radar.bat`, or `.\start_radar.ps1`).
3. Open `http://127.0.0.1:5173` in **Google Chrome** or **Microsoft Edge**, click **Connect STM32**, and select **STM32 Virtual ComPort (COMx)**.
