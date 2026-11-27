# ESP32 Dual-Core Real-Time Thermal Heatmap & 6-DOF AHRS System
### Industrial-Grade Embedded Edge Computing with FreeRTOS, C++17, and In-Situ Fault Detection & Isolation (FDI)

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg?style=flat&logo=c%2B%2B)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-Framework-orange.svg?style=flat&logo=platformio)](https://platformio.org/)
[![ESP32-C6 / ESP32](https://img.shields.io/badge/Hardware-ESP32--C6%20%2F%20ESP32-red.svg)](https://www.espressif.com/)
[![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green.svg)](https://www.freertos.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

An advanced, fail-operational embedded system built from scratch in **modern C++17** running on **FreeRTOS** for **ESP32 / ESP32-C6** microcontrollers. The architecture combines a **24x32 (768-pixel) MLX90640 Far-Infrared Thermal Camera Engine**, a **deterministic 6-DOF Attitude and Heading Reference System (AHRS)** with matrix algebra, an **asynchronous Fault Detection and Isolation (FDI)** safety layer, and a **zero-install embedded Web & BLE telemetry dashboard** capable of streaming full-frame radiometric thermal video and spatial orientation directly to smartphones and PCs over Wi-Fi SoftAP and BLE 5.0.

The firmware is designed with defensive programming and zero heap allocations in inner loops (`O(1)` determinism) and includes a high-fidelity synthetic physics simulator that seamlessly activates whenever physical I2C sensors are disconnected.

---

## 📑 Table of Contents
1. [Key Features](#-key-features)
2. [System Architecture](#-system-architecture)
3. [Thermal Imaging Engine & Web GUI](#-thermal-imaging-engine--web-gui)
4. [Fault Detection & Isolation (FDI)](#-fault-detection--isolation-fdi)
5. [Hardware & Pin Configuration](#-hardware--pin-configuration)
6. [Repository Structure](#-repository-structure)
7. [Getting Started](#-getting-started)
   - [Prerequisites](#prerequisites)
   - [Building & Flashing](#building--flashing)
8. [Connecting to the Web Dashboard](#-connecting-to-the-web-dashboard)
9. [Interactive Serial CLI & Fault Injection](#-interactive-serial-cli--fault-injection)
10. [Mathematical Matrix Engine & Self-Test Suite](#-mathematical-matrix-engine--self-test-suite)
11. [License](#-license)

---

## 🚀 Key Features

- **Dual-Core / Multi-Task Real-Time Scheduling:**
  - **Core 0 (Hard Real-Time, 100 Hz):** Dedicated to sensor acquisition, I2C bus recovery (9-clock pulse sequence), 24x32 radiometric frame decoding, Box-Muller Gaussian synthetic dynamics, and fault injection.
  - **Core 1 (Soft Real-Time & Networking):** Dedicated to 6-DOF kinematics integration, 3-sigma outlier rejection, covariance propagation, Wi-Fi SoftAP HTTP server, BLE GATT telemetry service, and VT100 terminal HUD.
- **24x32 IR Thermal Imaging Engine:**
  - Full radiometric temperature matrix processing (768 pixels, -40°C to +300°C dynamic range).
  - Client-side GPU-accelerated bilinear interpolation yielding smooth 640x480 thermal rendering.
  - Dynamic hotspot (red crosshair) and coldspot (blue crosshair) tracking with sub-pixel bounding.
  - Configurable isotherm threshold alarm (e.g., fire or elevated temperature detection).
  - Interactive temperature probe (touch/click anywhere on the thermal canvas for exact °C reading).
  - Multiple professional radiometric color palettes: **Ironbow**, **Turbo**, **Rainbow**, and **Grayscale (White-Hot / Black-Hot)**.
- **Fail-Operational Fault Detection & Isolation (FDI):**
  - Continuous circular-buffer variance monitoring detecting frozen/stuck sensors in `<20 ms`.
  - Statistical 3-sigma innovation filtering rejecting transient noise spikes and accelerometer saturation.
  - Automatic 9-clock I2C bus recovery protocol to clear line starvation without system resets.
  - NaN/Inf arithmetic trap handlers guarding matrix inversion against numerical poisoning.
- **Zero-Dependency Embedded Web Server & BLE:**
  - Self-hosted captive Wi-Fi SoftAP (`ESP32-Thermal-AHRS`) serving a responsive, touch-friendly HTML5/CSS3/JS dashboard stored in Flash `PROGMEM`.
  - Zero internet access or external routers required; directly accessible via mobile Safari/Chrome at `http://192.168.4.1`.
  - Bluetooth Low Energy (BLE 5.0) Nordic UART service for ultra-low-latency spatial telemetry.
  - High-performance binary/JSON REST endpoints (`/api/thermal`, `/api/imu`, `/api/battery`, `/api/status`).
- **Deterministic 3x3 Matrix Engine:**
  - Static memory footprint (`constexpr` and fixed stack allocations).
  - Matrix multiplication, transposition, 3x3 determinant calculation, Cramer's rule inversion, and Sylvester positive-definiteness testing.
  - Built-in 8-stage microsecond-benchmarked self-validation test suite.
- **Smart Power & Battery Telemetry:**
  - Integrated Li-Po battery voltage monitoring and state-of-charge (SoC) estimation.
  - TP4056 charging IC status detection with noise-filtered hysteresis.

---

## 🏛 System Architecture

```text
┌──────────────────────────────────────────┐       ┌──────────────────────────────────────────┐
│          ESP32 CORE 0 (PRO_CPU)          │       │          ESP32 CORE 1 (APP_CPU)          │
│       Hard Real-Time Sensor Engine       │       │       Estimation, Web Server & BLE       │
├──────────────────────────────────────────┤       ├──────────────────────────────────────────┤
│                                          │       │                                          │
│  [Task_Acquisition] (100 Hz / dt=10ms)   │       │  [Task_Estimation & Telemetry]           │
│  - FreeRTOS vTaskDelayUntil determinism  │       │  - 3x3 Calibration Matrix Transform      │
│  - I2C Hardware Polling & Bus Recovery   │       │  - Euler Kinematics & Quaternion Update  │
│  - 24x32 Far-IR Thermal Decoding         │       │  - Covariance Propagation (P = FPFᵀ + Q) │
│  - Box-Muller Gaussian Noise Generator   │       │  - Circular Ring-Buffer FDI (3-Sigma)    │
│  - Synthetic 6-DOF / Thermal Dynamics    │       │  - Wi-Fi SoftAP HTTP Web Server          │
│  - Interactive Fault Injector (CLI)      │       │  - BLE 5.0 Telemetry Streamer            │
│                                          │       │  - ANSI/VT100 Terminal HUD               │
│                                          │       │                                          │
└────────────────────┬─────────────────────┘       └────────────────────▲─────────────────────┘
                     │                                                  │
                     └─────────────► [FreeRTOS Queue] ──────────────────┘
                                (SensorPacket, Length: 10)
```

---

## 🌈 Thermal Imaging Engine & Web GUI

The embedded web interface is designed with a modern dark-mode glassmorphism aesthetic and optimized for mobile devices and desktop browsers.

| Palette | Description | Application |
| :---: | :--- | :--- |
| **Ironbow** | Classic thermal gradient (Black-Purple-Red-Orange-Yellow-White) | General thermal audit & mechanical inspection |
| **Turbo** | Google perceptually uniform high-contrast color scheme | Temperature anomaly screening & micro-gradient analysis |
| **Rainbow / Jet** | High-dynamic spectral distribution (Blue-Cyan-Green-Yellow-Red) | Highlighting subtle localized temperature deltas |
| **Grayscale** | Linear monochrome gradient (White-Hot or Black-Hot) | Security, night vision & structural boundary mapping |

### Real-Time Performance Optimizations:
- **Offscreen 32x24 Canvas + GPU Scaling:** Raw thermal matrices are rendered to an offscreen buffer using precomputed 256-entry 32-bit integer color Lookup Tables (LUT), then upscaled by hardware bilinear interpolation on the GPU, avoiding CPU bottlenecks and achieving seamless 60 FPS UI transitions.
- **Pan & Zoom Controls:** Supports multi-touch pinch-to-zoom and drag/pan navigation with dedicated reset controls.
- **Unified Telemetry Stream:** Thermal frame data and battery voltage/SoC are multiplexed into a single asynchronous payload to eliminate connection contention.

---

## 🛡 Fault Detection & Isolation (FDI)

The system enforces safety-critical robustness standards through mathematical sanity checks and anomaly detection:

1. **Stuck-At Sensor Anomaly (Zero Variance):**
   A sliding ring buffer monitors the empirical variance of the gyro/accel channels:
   $$\sigma^2 = \frac{1}{N} \sum_{i=1}^{N} (x_i - \mu)^2$$
   If variance falls below $\epsilon = 10^{-5}$ under dynamic conditions, the channel is classified as `FROZEN` within 20 milliseconds, triggering optical alarms and switching to synthetic dead-reckoning.
2. **Gross Outlier Rejection (3-Sigma Gate):**
   Incoming accelerometer samples exceeding the 3-sigma innovation bound ($|z_k - \hat{z}_k| > 3\sigma$) are clipped or rejected to prevent divergence during mechanical shocks.
3. **I2C Bus Lockup Recovery (Clock Starvation):**
   If a slave device holds `SDA` low, the bus recovery engine generates 9 manual clock pulses on `SCL` followed by an explicit `STOP` condition to release the bus without requiring a MCU reboot.
4. **NaN/Inf Numerical Guarding:**
   The matrix inversion kernel verifies the Sylvester criterion (positive definiteness) and checks for IEEE 754 floating-point exceptions (`std::isnan`, `std::isinf`), preventing state corruption.

---

## 🔌 Hardware & Pin Configuration

| Subsystem / Function | ESP32-C6 DevKit Pin | ESP32 Classic Pin | Notes |
| :--- | :---: | :---: | :--- |
| **I2C SDA** | `GPIO 6` | `GPIO 21` | MLX90640 (0x33) & MPU6050 (0x68) |
| **I2C SCL** | `GPIO 7` | `GPIO 22` | 400 kHz Fast-Mode, 4.7kΩ Pull-ups |
| **Status LED (Normal)** | `GPIO 15` | `GPIO 2` | Pulses during nominal operation (1 Hz heartbeat) |
| **Fault LED (FDI Alarm)**| `GPIO 18` | `GPIO 4` | Latches HIGH during active fault / sensor loss |
| **Battery Voltage ADC**  | `GPIO 2` | `GPIO 34` | 1/2 Resistor divider (Max 4.2V Li-Po) |
| **USB Serial / CDC**     | Native USB / UART | UART0 | 115200 Baud, ANSI/VT100 CLI |

---

## 📂 Repository Structure

```text
.
├── platformio.ini                   # PlatformIO build configuration (C++17, ESP32-C6 / ESP32)
├── README.md                        # Project documentation and technical manual
├── docs/                            # In-depth architectural logs and design notes
│   ├── ENGINEERING_LOG.md           # R&D engineering logs and testing history
│   └── SUNUM_NOTLARI_VE_PROJE_KILAVUZU.md
├── include/                         # Header files (C++ interfaces)
│   ├── config/
│   │   └── pins_and_constants.h     # Pin definitions, sensor registers, FreeRTOS priorities
│   ├── hardware/
│   │   ├── hw_interfaces.h          # I2C driver, bus recovery, and Box-Muller mock engine
│   │   ├── thermal_camera.h         # MLX90640 24x32 IR processing & hotspot extraction
│   │   └── ble_telemetry.h          # BLE GATT Nordic UART telemetry service
│   ├── math/
│   │   └── matrix_engine.h          # Deterministic 3x3 matrix algebra & Sylvester checks
│   ├── core/
│   │   └── state_estimator.h        # Circular ring buffer, AHRS kinematics, and FDI filters
│   └── web/
│       └── embedded_web_server.h    # Wi-Fi SoftAP and PROGMEM HTTP server
├── src/                             # C++ Source implementations
│   ├── hardware/
│   │   ├── hw_interfaces.cpp        # Hardware abstraction, synthetic noise, fault injection
│   │   ├── thermal_camera.cpp       # Thermal decoding, dynamic Gaussian mock targets
│   │   └── ble_telemetry.cpp        # BLE advertising & characteristic dispatching
│   ├── math/
│   │   └── matrix_engine.cpp        # Inversion, determinants, 8-stage verification suite
│   ├── core/
│   │   └── state_estimator.cpp      # Sliding-window variance, 3-sigma rejection, AHRS
│   ├── web/
│   │   └── embedded_web_server.cpp  # Embedded Web GUI, REST endpoints, GPU canvas
│   └── main.cpp                     # FreeRTOS setup, task dispatchers, CLI handler
└── web/                             # Standalone Web Dashboard (for local host usage)
    ├── index.html                   # HTML5 responsive user interface
    ├── style.css                    # Glassmorphism styling and dark-theme layout
    ├── app.js                       # Client-side renderer, WebSerial API, color LUTs
    └── server.py                    # Lightweight Python HTTP & proxy server
```

---

## 🛠 Getting Started

### Prerequisites
- [Visual Studio Code](https://code.visualstudio.com/) with the [PlatformIO IDE Extension](https://platformio.org/install/ide?install=vscode)
- USB-C cable to connect your ESP32-C6 or ESP32 development board.

### Building & Flashing

1. **Clone the repository:**
   ```bash
   git clone https://github.com/atkndmrcoglu/ESP32-Thermal-AHRS.git
   cd ESP32-Thermal-AHRS
   ```

2. **Build the firmware:**
   ```bash
   pio run
   ```

3. **Upload to ESP32:**
   ```bash
   pio run -t upload
   ```

4. **Open the Serial Monitor:**
   ```bash
   pio device monitor -b 115200
   ```

---

## 🌐 Connecting to the Web Dashboard

### Mode A: Direct Wi-Fi SoftAP (Zero Installation)
The microcontroller operates its own isolated Wi-Fi access point:
1. Power on the ESP32 board.
2. On your smartphone, tablet, or laptop, connect to the Wi-Fi network:
   - **SSID:** `ESP32-Thermal-AHRS`
   - **Password:** `22051806`
3. Open any web browser and navigate to:
   ```text
   http://192.168.4.1
   ```
4. The dashboard will load instantly from the microcontroller's Flash memory.

### Mode B: Local Desktop Server (Optional)
To run the dashboard locally on a workstation with WebSerial support:
```bash
python3 web/server.py 8080
```
Then navigate to `http://localhost:8080` in Chrome/Edge.

---

## ⌨️ Interactive Serial CLI & Fault Injection

When connected via serial terminal (115200 baud), the system provides an interactive command-line interface for telemetry and testing:

| Key | Function | Description |
| :---: | :--- | :--- |
| **`1`** | **Inject Stuck-At Fault** | Freezes sensor readings to verify FDI circular-buffer variance alarm (`<20 ms`). |
| **`0`** | **Clear Faults (Nominal)** | Restores system to nominal operation and turns off fault LED. |
| **`2`** | **Inject Noise Burst** | Introduces high-amplitude Gaussian noise to test 3-sigma innovation filtering. |
| **`3`** | **Inject Bus Deadlock** | Simulates I2C clock line lockup to trigger the 9-pulse bus recovery sequence. |
| **`4`** | **Inject NaN/Inf Poison** | Injects invalid IEEE 754 floats to test arithmetic exception traps. |
| **`r`** | **Single-Cycle Inspection**| Dumps instantaneous state vector, covariance diagonals, and sensor packets. |
| **`t`** | **Matrix Self-Test Suite** | Executes the 8-stage deterministic matrix engine benchmark. |
| **`b`** | **Battery Telemetry** | Displays Li-Po cell voltage, percentage, and TP4056 charging status. |
| **`d`** | **VT100 Live HUD** | Toggles ANSI terminal full-screen real-time dashboard. |
| **`s`** | **System Diagnostics** | Prints FreeRTOS task high-water marks, free heap, and uptime. |
| **`c`** | **Continuous Telemetry** | Toggles 10 Hz continuous ASCII stream on UART. |
| **`m`** | **Mock / Physical Mode** | Toggles between physical hardware I2C and synthetic physics mock engine. |
| **`w`** | **Wi-Fi & Web Info** | Prints IP addresses, SoftAP clients, and server configuration. |

---

## 🧮 Mathematical Matrix Engine & Self-Test Suite

The onboard math engine computes coordinate transforms and covariance updates deterministically without dynamic allocations:

- **Attitude Kinematics:**
  $$\dot{\mathbf{q}} = \frac{1}{2} \mathbf{\Omega}(\boldsymbol{\omega}) \mathbf{q}$$
- **Covariance Propagation:**
  $$\mathbf{P}_{k|k-1} = \mathbf{F}_k \mathbf{P}_{k-1|k-1} \mathbf{F}_k^T + \mathbf{Q}_k$$
- **Sylvester Positive-Definiteness:**
  Verifies that all leading principal minors of the error covariance matrix $\mathbf{P}$ remain strictly positive ($\Delta_1 > 0, \Delta_2 > 0, \Delta_3 > 0$), guaranteeing filter stability.

Pressing **`t`** in the Serial Monitor executes the verification suite and reports execution timings in microseconds:
```text
[TEST 1] 3x3 Determinant Verification ................ PASS (1.2 µs)
[TEST 2] Identity Matrix Inversion .................... PASS (2.4 µs)
[TEST 3] Diagonal Scaling Inversion ................... PASS (2.6 µs)
[TEST 4] General 3x3 Inversion (A * A⁻¹ = I) .......... PASS (4.1 µs)
[TEST 5] Singular Matrix Detection (Det = 0) .......... PASS (1.1 µs)
[TEST 6] Sylvester Positive-Definite Criterion ....... PASS (1.8 µs)
[TEST 7] Non-Positive-Definite Trap .................. PASS (1.5 µs)
[TEST 8] Covariance Propagation (FPFᵀ + Q) ............ PASS (5.8 µs)
=============================================================
ALL 8 MATRIX ENGINE SUITE TESTS PASSED SUCCESSFULLY!
```

---

## 📄 License

This project is licensed under the **MIT License** - see the [LICENSE](LICENSE) file for details.
