# UAV Thermal Sensing & Live Web Telemetry Module (nanoESP32-C6 + GY-906 MLX90614)

A modular, fault-tolerant embedded C++17 (Arduino Framework / PlatformIO) firmware and real-time local web telemetry workstation built for **nanoESP32-C6 v1.0** and the **GY-906 MLX90614** non-contact single-point infrared temperature sensor.

> **Author:** Atakan DEMİRCİOĞLU  
> **Advisor:** Dr. Öğr. Üyesi Melih ERŞEN  
> **Repository:** https://github.com/atkndmrcoglu/ESP32-Thermal-AHRS

---

## Key Features

- **Real Hardware I2C Driver (`GY-906 MLX90614`):**
  - Explicitly initializes I2C on **SDA = GPIO 6**, **SCL = GPIO 7** at **100 kHz** (`Wire.begin(6, 7)`).
  - Scans the I2C bus for address `0x5A` and reads both **ambient** and **object** temperatures via `Adafruit_MLX90614`.
  - Validates every reading against `NaN`/`Inf` (`std::isfinite`) and physical bounds (`[-40 °C, 380 °C]`).
  - **Non-Locking Fault Tolerance:** Never halts with `while(1)` if I2C or sensor initialization fails; safely degrades to synthetic fallback (`[MOCK]`) so host/UAV tasks stay responsive.
- **Sliding Matrix Validation Engine (`MatrixValidator`):**
  - Aggregates single-point `MLX90614` readings into a **4×4 sliding time-window matrix** and computes `min`, `max`, `mean`, and `trace` (`Tr(M)`).
  - Includes a built-in **4-step epsilon-tolerant reference test suite** (`eps = 0.001`) covering known 3×3 matrix statistics, `NaN` detection, `Inf` detection, and dimension mismatch checks.
  - Optional `COMPAT_32X24_MOCK` mode preserves legacy `MLX90640` (`24×32`) matrix validation while explicitly labeling real hardware data as single-point `MLX90614`.
- **Interactive Serial Monitor CLI (`115200 baud`):**
  - Tagged output (`[OK]`, `[WARN]`, `[MOCK]`, `[TEST]`) designed for live demonstrations.
  - Commands: `r` (single reading + 4×4 matrix report), `t` (run 4/4 reference tests), `m` (toggle mock mode), `c` (32×24 compatibility check), `s` (full system status summary).
- **Real-Sensor-Only Local Web Workstation (`web/server.py`):**
  - All mock/simulator data has been removed from the web UI (`web/app.js`, `web/index.html`).
  - `web/server.py` bridges live `MLX90614` readings from the ESP32-C6 USB-UART port directly to `http://localhost:8080/api/thermal` (filtering out any `[MOCK]` lines and returning HTTP `503` if no live sensor is connected).

---

## Hardware Architecture

| Component | Model / Details |
| :--- | :--- |
| **MCU** | nanoESP32-C6 v1.0 (RISC-V, 160 MHz, 320 KB RAM, 4 MB Flash) |
| **IR Sensor** | GY-906 MLX90614 (Single-point non-contact IR, I2C `0x5A`) |
| **I2C Pins** | `SDA = GPIO 6`, `SCL = GPIO 7` (`100 kHz`) |
| **Power** | TP4056 charger + 3.7 V Li-Po / USB 5 V |
| **Firmware** | PlatformIO, Arduino Framework, C++17, `Adafruit MLX90614 Library` |
| **Web Bridge** | Python 3 (`pyserial`), HTML5 Canvas / JavaScript (`localhost:8080`) |

---

## Project Structure

```text
├── platformio.ini                     # ESP32-C6 build config, UART0 serial, Adafruit MLX90614 dep
├── include/
│   ├── config/pins_and_constants.h    # GPIO 6/7, baud rate, thresholds, matrix sizes, feature flags
│   ├── hardware/mlx90614_driver.h     # Non-locking MLX90614 I2C driver interface
│   └── math/matrix_validator.h        # 4×4 sliding matrix & epsilon reference test interface
├── src/
│   ├── main.cpp                       # Periodic telemetry loop & serial CLI (r, t, m, c, s)
│   ├── hardware/mlx90614_driver.cpp   # I2C scan, safe read, NaN/Inf check, mock fallback
│   └── math/matrix_validator.cpp      # Matrix stats, trace, reference tests, 32×24 compat check
├── web/
│   ├── server.py                      # Local HTTP server + live ESP32 USB-UART (/api/thermal) bridge
│   ├── index.html                     # Live thermal workstation UI (mock-free)
│   ├── app.js                         # Real-time canvas renderer & telemetry client
│   └── style.css                      # Workstation styling
└── docs/poster/
    ├── GrupNo_IHA_TermalModul_Poster.html  # Editable A3 portrait poster source
    └── GrupNo_IHA_TermalModul_Poster.pdf   # Print-ready A3 PDF poster
```

---

## Build, Flash & Run

### 1. Build and Upload Firmware (PlatformIO)
```bash
pio run -e esp32c6 --target upload
```

### 2. Live Serial Monitor (`115200 baud`)
```bash
pio device monitor -b 115200
```
- `r` — Take a single measurement and print the 4×4 sliding matrix + stats.
- `t` — Run the 4/4 epsilon-tolerant matrix validation test suite.
- `m` — Toggle forced mock mode on/off.
- `c` — Run the 32×24 `MLX90640` compatibility check (explicitly labeled synthetic).
- `s` — Print full system status summary (I2C, sensor, counters, matrix stats).

### 3. Launch Live Local Web Workstation
```bash
python3 web/server.py 8080
```
Open `http://localhost:8080` in your browser to view live `MLX90614` readings streamed directly from the connected ESP32-C6.

---

## Measured Hardware Results

| Metric | Target | Measured (Live Hardware) |
| :--- | :--- | :--- |
| I2C Sensor Detection (`0x5A`) | 100% | 100% (`0x5A` verified on GPIO 6/7) |
| Matrix Reference Tests | 4/4 | 4/4 passed (`eps = 0.001`) |
| Live Reading (`Obj / Amb`) | Valid | `21.0 °C / 23.1 °C` (`MLX90614`) |
| RAM Usage | ≤ 15% | 4.9% (`16,032 B` / `327,680 B`) |
| Flash Usage | ≤ 25% | 8.8% (`277,153 B` / `3,145,728 B`) |
| Mock Fallbacks (Live Test) | 0 | 0 (`Fallback = 0`) |
