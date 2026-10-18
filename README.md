# ⚡ IoT-Based Smart Energy Meter with AI & Anti-Theft Protection

[![ESP32](https://img.shields.io/badge/Microcontroller-ESP32-blue?logo=espressif&logoColor=white)](https://www.espressif.com/)
[![Arduino](https://img.shields.io/badge/Framework-Arduino-00979D?logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Blynk IoT](https://img.shields.io/badge/IoT%20Cloud-Blynk%202.0-24C48E?logo=blynk&logoColor=white)](https://blynk.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Status: Patent Documented](https://img.shields.io/badge/Status-Patent%20Documented-orange.svg)](docs/patent/)

An intelligent, cloud-connected **IoT Smart Energy Meter** built with **ESP32**, **ACS712 current sensing**, **SSD1306 OLED display**, and **Blynk IoT Cloud**. The system features real-time power consumption telemetry, automated overload protection, and an intelligent **anti-theft detection algorithm** that triggers immediate relay cutoff and acoustic alarms upon unauthorized load bypassing.

---

## 📌 Table of Contents
- [Key Features](#-key-features)
- [System Architecture](#-system-architecture)
- [Hardware Specifications](#-hardware-specifications)
- [Wiring & Pin Configuration](#-wiring--pin-configuration)
- [Detection Algorithms](#-detection-algorithms)
  - [Zero-Point Calibration](#1-zero-point-calibration)
  - [Current & Power Calculation](#2-current--power-calculation)
  - [Anti-Theft Detection](#3-anti-theft-detection)
  - [Overload Protection](#4-overload-protection)
- [Blynk IoT Cloud Integration](#-blynk-iot-cloud-integration)
- [Hardware Prototype Gallery](#-hardware-prototype-gallery)
- [Repository Structure](#-repository-structure)
- [Getting Started](#-getting-started)
- [Patent & Documentation](#-patent--documentation)
- [License & Author](#-license--author)

---

## 🚀 Key Features

- **⚡ Real-Time Energy Telemetry**: Accurately measures Line Voltage (230V), Load Current (A), and Active Power (W) at high sampling frequency.
- **🛡️ Intelligent Anti-Theft Detection**: Employs delta-current derivative tracking ($\Delta I > 1.5\text{ A}$) to detect illegal power tapping and phase-to-ground bypasses.
- **⚡ Automatic Overload Tripping**: Fast-acting solid-state relay protection activates when current exceeds safe thresholds ($I \ge 5.0\text{ A}$).
- **☁️ Blynk 2.0 Cloud Dashboard**: Real-time telemetry streaming to mobile (iOS/Android) and web dashboards with event logging and system status indicator.
- **🖥️ On-Device OLED Visualization**: 0.96" 128x64 graphic OLED presents live voltage, current, wattage, relay state, and alert notifications.
- **🔊 Multi-Tiered Alerting**: Integrated buzzer triggers sound alarms while the cloud logs `THEFT`, `OVERLOAD`, or `NORMAL` states.

---

## 📐 System Architecture

The following diagram illustrates the hardware interconnection between the ESP32 microcontroller, ACS712 sensor, OLED screen, relay switch, and cloud interfaces:

```
                  +---------------------------------------------------+
                  |                 230V AC Mains                     |
                  +-------------------------+-------------------------+
                                            |
                                            v
                                  [ ACS712 Current Sensor ]
                                            |
                                            v (GPIO 34 ADC)
+-----------------------+         +---------+---------+         +-----------------------+
|  0.96" SSD1306 OLED   |<--------|                   |-------->|   5V Relay Module     |
|   (I2C: GPIO 21, 22)  |  (I2C)  |       ESP32       | (GPIO26)|   (Load Disconnect)   |
+-----------------------+         |  Microcontroller  |         +-----------------------+
                                  |                   |
+-----------------------+         |    (Dual-Core)    |         +-----------------------+
|    Blynk IoT Cloud    |<=======>|                   |-------->|     Active Buzzer     |
|  (Wi-Fi 2.4 GHz IoT)  | (TCP/IP)|                   | (GPIO27)|    (Audio Warning)    |
+-----------------------+         +-------------------+         +-----------------------+
```

### Circuit Connection Diagram
![ESP32 Connection Diagram](assets/diagrams/ESP32_connection_diagram.png)

---

## 🧰 Hardware Specifications

| Component | Specification / Model | Purpose |
| :--- | :--- | :--- |
| **Microcontroller** | ESP32 DevKit V1 (ESP-WROOM-32) | Core compute, Wi-Fi connectivity, ADC & I2C bus |
| **Current Sensor** | ACS712ELCTR-05B / 20A Hall Effect | Galvanically isolated AC current sensing (185 mV/A) |
| **Display Unit** | 0.96" SSD1306 Monochrome OLED | Real-time on-board visual status dashboard |
| **Switching Element** | 5V Single Channel Relay with Optocoupler | Automatic load shedding and safety isolation |
| **Acoustic Indicator**| 5V Active Electromagnetic Buzzer | Audible alert on hazard detection |
| **Power Supply** | 5V / 2A DC Step-Down / USB Module | Regulated power delivery for logic and sensors |

---

## 🔌 Wiring & Pin Configuration

| ESP32 GPIO | Connected Module | Module Pin | Signal / Function |
| :---: | :---: | :---: | :--- |
| **GPIO 34** | ACS712 Current Sensor | `OUT` | Analog Voltage Output (ADC1_CH6) |
| **GPIO 21** | SSD1306 OLED Display | `SDA` | I2C Serial Data |
| **GPIO 22** | SSD1306 OLED Display | `SCL` | I2C Serial Clock |
| **GPIO 26** | 5V Relay Module | `IN` | Digital Output (Active HIGH Trigger) |
| **GPIO 27** | 5V Active Buzzer | `+` (VCC) | Digital Output (Alarm Sounder) |
| **3V3 / 5V** | Sensors & OLED | `VCC` | DC Regulated Power |
| **GND** | All Peripherals | `GND` | Common Circuit Ground |

---

## 🧠 Detection Algorithms

### 1. Zero-Point Calibration
At startup, the firmware samples the analog pin 100 times to calculate the quiescent DC offset voltage of the hall sensor:

$$\text{zeroOffset} = \frac{1}{100} \sum_{i=1}^{100} \text{ADC}_i$$

### 2. Current & Power Calculation
The raw analog sample difference is converted into True RMS current:

$$I_{\text{load}} = \left| \frac{\text{ADC} - \text{zeroOffset}}{4095.0} \times 3.3 \right| \times \frac{1}{\text{Sensitivity (0.185 V/A)}}$$

$$P_{\text{active}} = V_{\text{line}} \times I_{\text{load}} \quad (V_{\text{line}} = 230\text{ V})$$

### 3. Anti-Theft Detection
Unauthorized load taps or secondary bypass loops generate abrupt step changes in current:

$$\text{Theft Condition}: \quad \left| I_{\text{current}} - I_{\text{previous}} \right| > 1.5\text{ A}$$

When triggered:
1. Relay de-energizes the main supply line.
2. Piezo buzzer sounds continuous acoustic alert.
3. Blynk Virtual Pin `V3` updates status to `"THEFT"`.

### 4. Overload Protection
To prevent fire hazards and wiring breakdown:

$$\text{Overload Condition}: \quad I_{\text{current}} \ge 5.0\text{ A}$$

When triggered:
1. Relay immediately cuts power to the load.
2. Buzzer alerts occupants.
3. Cloud dashboard flags `"OVERLOAD"`.

---

## ☁️ Blynk IoT Cloud Integration

The project communicates with Blynk IoT Cloud over secure Wi-Fi at a telemetry reporting interval of 2 seconds.

### Virtual Pin Datastreams
| Datastream Name | Virtual Pin | Data Type | Units / Values | Description |
| :--- | :---: | :---: | :---: | :--- |
| **Line Voltage** | `V0` | Float | $\text{V}$ | Grid line voltage |
| **Load Current** | `V1` | Float | $\text{A}$ | Real-time current drawn |
| **Active Power** | `V2` | Float | $\text{W}$ | Calculated power usage |
| **System Status** | `V3` | String | `NORMAL` / `THEFT` / `OVERLOAD` | Security and safety state |

---

## 📸 Hardware Prototype Gallery

| Hardware Setup | Live Output Display |
| :---: | :---: |
| ![Hardware Setup](assets/hardware/project_hardware_setup.png) | ![Output Display](assets/hardware/project_output_display.png) |

| Prototype View 1 | Prototype View 2 | Prototype View 3 |
| :---: | :---: | :---: |
| ![Prototype 1](assets/hardware/hardware_prototype_view_1.jpeg) | ![Prototype 2](assets/hardware/hardware_prototype_view_2.jpeg) | ![Prototype 3](assets/hardware/hardware_prototype_view_3.jpeg) |

| Prototype View 4 | Prototype View 5 | Circuit Detail |
| :---: | :---: | :---: |
| ![Prototype 4](assets/hardware/hardware_prototype_view_4.jpeg) | ![Prototype 5](assets/hardware/hardware_prototype_view_5.jpeg) | ![Circuit Detail](assets/hardware/hardware_circuit_detail.png) |

> 📹 **Demonstration Video**: A full end-to-end hardware video demonstration is available in [`assets/demo/AI_Smart_Energy_Monitoring.mp4`](assets/demo/AI_Smart_Energy_Monitoring.mp4).

---

## 📂 Repository Structure

```
IOT_BASED_SMART_ENERGY_METER/
├── .gitignore
├── LICENSE
├── README.md
├── firmware/
│   └── smart_energy_meter/
│       └── smart_energy_meter.ino       # ESP32 Arduino sketch
├── docs/
│   ├── patent/
│   │   ├── Smart_Energy_Meter_Patent.pdf
│   │   ├── ABSTRACT.pdf
│   │   ├── COMPLETE-SPECIFICATION.pdf
│   │   ├── DRAWINGS.pdf
│   │   └── WE-CLAIMS.pdf
│   └── reports/
│       ├── AI_Based_Smart_Energy_Monitoring_Project_Report.pdf
│       └── PPT_AI_Smart_Power_Monitoring_and_Optimization.pdf
└── assets/
    ├── diagrams/
    │   ├── ESP32_connection_diagram.png
    │   ├── System_Mind_Map.png
    │   ├── System_Architecture_Dec21.png
    │   └── System_Concept_Dec18.png
    ├── hardware/
    │   ├── project_hardware_setup.png
    │   ├── project_output_display.png
    │   ├── hardware_prototype_view_1.jpeg ... 6.jpeg
    │   └── hardware_circuit_detail.png
    └── demo/
        └── AI_Smart_Energy_Monitoring.mp4
```

---

## 💻 Getting Started

### Prerequisites
1. **Arduino IDE** (version 2.x or later recommended).
2. Install the **ESP32 Board Package** in Arduino IDE:
   - `Preferences` -> `Additional Boards Manager URLs` -> Add:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Go to `Boards Manager`, search for `esp32`, and click **Install**.

3. Install Required Libraries via Library Manager (`Ctrl + Shift + I`):
   - `Blynk` by Volodymyr Shymanskyy
   - `Adafruit SSD1306` by Adafruit
   - `Adafruit GFX Library` by Adafruit

### Configuration & Flashing
1. Clone this repository:
   ```bash
   git clone https://github.com/ramadineshkumar13-design/IOT_BASED_SMART_ENERGY_METER.git
   ```
2. Open `firmware/smart_energy_meter/smart_energy_meter.ino` in Arduino IDE.
3. Update your **Blynk credentials** and **Wi-Fi network details**:
   ```cpp
   #define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
   #define BLYNK_TEMPLATE_NAME "Smart Energy meter"
   #define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

   char ssid[] = "YOUR_WIFI_SSID";
   char pass[] = "YOUR_WIFI_PASSWORD";
   ```
4. Connect the ESP32 via Micro-USB, select board **ESP32 Dev Module**, choose the correct COM port, and click **Upload**.
5. Open Serial Monitor at **115200 baud** to verify sensor calibration and Wi-Fi connection.

---

## 📜 Patent & Documentation

This invention and its anti-theft energy monitoring architecture are fully documented under patent specifications and academic submissions:
- 📄 [Complete Patent Specification](docs/patent/COMPLETE-SPECIFICATION.pdf)
- 📄 [Patent Claims Document](docs/patent/WE-CLAIMS.pdf)
- 📄 [Technical Drawings](docs/patent/DRAWINGS.pdf)
- 📄 [Project Presentation (PPT)](docs/reports/PPT_AI_Smart_Power_Monitoring_and_Optimization.pdf)

---

## 👤 Author & License

- **Developer / Inventor**: [Dinesh Kumar R](https://github.com/ramadineshkumar13-design)
- **License**: This project is licensed under the **MIT License** - see the [LICENSE](LICENSE) file for details.
