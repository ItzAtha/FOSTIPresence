# 🔌 FOSTIPresence — IoT Firmware (ESP32)

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange?style=flat-square&logo=platformio)](https://platformio.org/)
[![C++](https://img.shields.io/badge/Language-C%2B%2B-00599C?style=flat-square&logo=c%2B%2B)](https://isocpp.org/)
[![License](https://img.shields.io/badge/License-GPLv3-green?style=flat-square)](LICENSE)
[![Architecture diagram](https://gitdiagram.com/diagram-badge.svg)](https://gitdiagram.com/itzatha/fostipresence?utm_source=readme&utm_medium=badge)

**FOSTIPresence** is an **ESP32 (PlatformIO)** firmware for FOSTI's smart attendance hardware device. It handles ID card scanning, renders graphical interfaces on an OLED display, communicates with the mobile application via **Bluetooth Low Energy (BLE)**, and synchronizes data through a cellular modem module.

---

## 📑 Table of Contents

- [Repository Ecosystem](#-repository-ecosystem)
- [Key Features](#-key-features)
- [Module Architecture & Tech Stack](#-module-architecture--tech-stack)
- [Directory Structure](#-directory-structure)
- [Hardware & Pinout](#-hardware--pinout)
- [Prerequisites](#-prerequisites)
- [Installation, Build, & Flashing](#-installation-build--flashing)
- [Contributing](#-contributing)
- [License](#-license)

---

## 🔗 Repository Ecosystem

This project is part of the FOSTI attendance system _polyrepo_ architecture:

| Component        | Technology                           | Repository                                                                                      |
| :--------------- | :----------------------------------- | :---------------------------------------------------------------------------------------------- |
| **IoT Firmware** | ESP32 (PlatformIO)                   | [`itzatha/fostipresence`](https://github.com/itzatha/fostipresence)                             |
| **Mobile App**   | Flutter (Android), BLE               | [`itzatha/fostipresenceapp`](https://github.com/itzatha/fostipresenceapp)                       |
| **Backend API**  | Node.js, Express, TypeScript, Prisma | [`airlanggapradana/fosti_presensi_api`](https://github.com/airlanggapradana/fosti_presensi_api) |

```text
[ESP32 FOSTIPresence] <--(BLE)--> [FOSTIPresenceApp (Android)] <--(REST API)--> [fosti_presensi_api]
          |
          +----(Cellular Modem / HTTP)----> [fosti_presensi_api]
```

---

## ✨ Key Features

- **Bluetooth Connectivity (BLE):** Communicates in real time with `FOSTIPresenceApp` for device configuration and attendance data transmission via `BluetoothManager`.
- **Cellular Modem Connectivity:** Supports standalone network data transmission using a cellular modem module via `ModemManager`.
- **Data Management:** Handles data storage and structure management via `DatabaseManager` along with custom lightweight data structures (`ArrayList`, `HashMap`).
- **Graphical Display Interface:** Includes built-in bitmap assets for the FOSTI logo, app icon, ID card icon, and user icon.

---

## 🛠 Module Architecture & Tech Stack

- **Build System:** PlatformIO (`platformio.ini`)
- **Language:** C/C++ (formatted using `.clang-format`)
- **Internal Modules (`lib/`):**
  - `BluetoothManager`: Manages BLE connections, data transmission, and callbacks.
  - `ModemManager`: Manages cellular modem initialization and network communication.
  - `DatabaseManager`: Manages data storage, lookups, and synchronization.
  - `Collections`: Lightweight custom data structure implementations (`ArrayList`, `HashMap`, `TypeTraits`) for ESP32 memory efficiency.

### Architecture Diagram

[![Architecture diagram of itzatha/fostipresence](https://gitdiagram.com/itzatha/fostipresence/diagram.png)](https://gitdiagram.com/itzatha/fostipresence?utm_source=readme&utm_medium=picture)

---

## 📂 Directory Structure

```text
fostipresence/
├── .vscode/
│   └── extensions.json           # Recommended VS Code extensions (PlatformIO, C/C++)
├── include/
│   ├── appIconBitmaps.h          # App icon bitmap asset
│   ├── fostiLogoBitmaps.h        # FOSTI logo bitmap asset
│   ├── idCardIconBitmaps.h       # ID card icon bitmap asset
│   └── userIconBitmaps.h         # User icon bitmap asset
├── lib/
│   ├── BluetoothManager/         # Bluetooth (BLE) communication module
│   ├── Collections/              # Custom data structures (ArrayList, HashMap, TypeTraits)
│   ├── DatabaseManager/          # Internal device data management module
│   └── ModemManager/             # Cellular modem communication module
├── src/
│   └── main.cpp                  # Main entry point & device workflow orchestration
├── .clang-format                 # C/C++ code formatting standard
├── .gitignore
├── LICENSE
├── platformio.ini                # ESP32 board, framework, & lib_deps configuration
└── README_EN.md
```

---

## 🧰 Hardware & Pinout

### 1. Cellular Modem Module (UART)

| Modem Pin     | ESP32 Pin             | Notes                                                             |
| :------------ | :-------------------- | :---------------------------------------------------------------- |
| `VCC`         | `External 4V–5V (2A)` | External power supply required (do not power from ESP32 3.3V pin) |
| `GND`         | `GND`                 | **Common Ground** (connect ESP32 GND & Power Supply GND)          |
| `TX`          | `GPIO 26`             | Connect Modem TX to ESP32 RX (crossed)                            |
| `RX`          | `GPIO 25`             | Connect Modem RX to ESP32 TX (crossed)                            |
| `RST` / `PWR` | -                     | _(Optional)_ Modem reset/power control                            |

### 2. RFID MFRC522 Module (SPI)

| RFID Pin   | ESP32 Pin | Notes                                         |
| :--------- | :-------- | :-------------------------------------------- |
| `3.3V`     | `3.3V`    | 3.3V operating voltage (do not connect to 5V) |
| `GND`      | `GND`     | **Common Ground** (connect to ESP32 GND)      |
| `SDA (SS)` | `GPIO 5`  | Dedicated RFID Chip Select                    |
| `SCK`      | `GPIO 18` | Shared SPI Clock                              |
| `MOSI`     | `GPIO 23` | Shared SPI MOSI                               |
| `MISO`     | `GPIO 19` | Shared SPI MISO                               |
| `RST`      | `GPIO 21` | _(Optional)_ RFID reset control               |

### 3. Bluetooth Low Energy (BLE)

| BLE Pin | ESP32 Pin | Notes                                                    |
| :------ | :-------- | :------------------------------------------------------- |
| `3.3V`  | `3.3V`    | 3.3V operating voltage (do not connect to 5V)            |
| `GND`   | `GND`     | **Common Ground** (connect ESP32 GND & Power Supply GND) |
| `TX`    | `GPIO 33` | Connect BLE TX to ESP32 RX (crossed)                     |
| `RX`    | `GPIO 27` | Connect BLE RX to ESP32 TX (crossed)                     |
| `RST`   | -         | _(Optional)_ Bluetooth (BLE) reset control               |

### 4. LCD OLED 172x320 (SPI)

| OLED Pin | ESP32 Pin | Notes                                         |
| :------- | :-------- | :-------------------------------------------- |
| `3.3V`   | `3.3V`    | 3.3V operating voltage (do not connect to 5V) |
| `GND`    | `GND`     | **Common Ground** (connect to ESP32 GND)      |
| `MOSI`   | `GPIO 2`  | Shared SPI MOSI                               |
| `SCLK`   | `GPIO 15` | Shared SPI Clock                              |
| `CS`     | `GPIO 4`  | Dedicated OLED Chip Select                    |
| `DC`     | `GPIO 22` | Data/Command control pin                      |
| `RST`    | `GPIO 17` | _(Optional)_ OLED LCD reset control           |

---

## 📋 Prerequisites

- [Visual Studio Code](https://code.visualstudio.com/) with the [PlatformIO IDE](https://platformio.org/) extension (see `.vscode/extensions.json`).
- USB-to-UART driver (`CP210x` or `CH340`) matching your ESP32 board.
- A USB cable that supports data transfer.

---

## 🚀 Installation, Build, & Flashing

### 1. Clone the Repository

```bash
git clone https://github.com/itzatha/fostipresence.git
cd fostipresence
```

### 2. Project Configuration

Ensure all dependencies listed in `platformio.ini` are downloaded automatically when opening the project in VS Code / PlatformIO. If network credentials or API endpoints are required, configure them before compiling.

### 3. Build & Upload Firmware

Connect the ESP32 to your computer, then run the following commands in the PlatformIO terminal:

```bash
# Compile the firmware
pio run

# Upload the firmware to ESP32
pio run --target upload

# Monitor serial logs from ESP32
pio device monitor
```

> ⚠️ **Flashing Tip:** If you encounter `Failed to connect to ESP32`, press and hold the **BOOT** button on the ESP32 board while the _connecting_ phase is in progress.

---

## 🤝 Contributing

Contributions are always welcome! If you would like to add new modules in `lib/`, update bitmap assets, or fix firmware bugs, please read the full branching workflow, `.clang-format` standards, and **file placement guide** in [CONTRIBUTING_EN.md](CONTRIBUTING_EN.md).

---

## 📄 License

This project is licensed under the terms specified in the [LICENSE](LICENSE) file.
