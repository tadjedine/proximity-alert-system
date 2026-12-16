# Sweeping Ultrasonic Radar Web App (`web_radar`)

Minimal, live-only Web Serial radar dashboard for the STM32F411 Black Pill + HC-SR04 + SG90 servo (`demo/radar-servo`).

## Launch

From the repository root (`proximity-alert-system/`), run any of:

- **Git Bash / PowerShell / CMD:**
  ```bash
  node web_radar/server.mjs
  ```
- **Windows Explorer / CMD:** double-click `start_radar.bat`
- **PowerShell:** `.\start_radar.ps1`

This starts a zero-dependency local server on `http://127.0.0.1:5173` and opens it in your browser.

> **Note:** Open the URL in **Google Chrome** or **Microsoft Edge** (Web Serial API is required and only works over `http://localhost` / `http://127.0.0.1`, not `file://`).

## Connect to STM32

1. Plug the Black Pill into your PC via a **data-capable USB-C cable** (`PA11`/`PA12`).
2. Click **Connect STM32** in the top-right corner and select **STM32 Virtual ComPort (COMx)**.
3. The live sweeping radar, angle, distance, and `SAFE` / `CAUTION` / `DANGER` / `ESTOP` status update automatically at ~22 Hz.
