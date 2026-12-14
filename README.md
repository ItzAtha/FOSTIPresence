# 🔌 FOSTIPresence — Firmware IoT (ESP32)

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange?style=flat-square&logo=platformio)](https://platformio.org/)
[![C++](https://img.shields.io/badge/Language-C%2B%2B-00599C?style=flat-square&logo=c%2B%2B)](https://isocpp.org/)
[![License](https://img.shields.io/badge/License-GPLv3-green?style=flat-square)](LICENSE)
[![Architecture diagram](https://gitdiagram.com/diagram-badge.svg)](https://gitdiagram.com/itzatha/fostipresence?utm_source=readme&utm_medium=badge)

**FOSTIPresence** adalah _firmware_ berbasis **ESP32 (PlatformIO)** untuk perangkat keras presensi pintar organisasi FOSTI. Perangkat ini menangani pembacaan kartu identitas (_ID Card_), menampilkan antarmuka grafis pada layar, berkomunikasi dengan aplikasi mobile melalui **Bluetooth Low Energy (BLE)**, serta menyinkronkan data melalui modul modem seluler.

---

## 📑 Daftar Isi

- [Ekosistem Repositori](#-ekosistem-repositori)
- [Fitur Utama](#-fitur-utama)
- [Arsitektur Modul &amp; Tech Stack](#-arsitektur-modul--tech-stack)
- [Struktur Direktori](#-struktur-direktori)
- [Perangkat Keras &amp; Pinout](#-perangkat-keras--pinout)
- [Prasyarat](#-prasyarat)
- [Instalasi, Build, &amp; Flashing](#-instalasi-build--flashing)
- [Kontribusi](#-kontribusi)
- [Lisensi](#-lisensi)

---

## 🔗 Ekosistem Repositori

Proyek ini merupakan bagian dari arsitektur _polyrepo_ sistem presensi FOSTI:

| Komponen            | Teknologi                            | Repositori                                                                                      |
| :------------------ | :----------------------------------- | :---------------------------------------------------------------------------------------------- |
| **Firmware IoT**    | ESP32 (PlatformIO)                   | [`itzatha/fostipresence`](https://github.com/itzatha/fostipresence)                             |
| **Aplikasi Mobile** | Flutter (Android), BLE               | [`itzatha/fostipresenceapp`](https://github.com/itzatha/fostipresenceapp)                       |
| **Backend API**     | Node.js, Express, TypeScript, Prisma | [`airlanggapradana/fosti_presensi_api`](https://github.com/airlanggapradana/fosti_presensi_api) |

```text
[ESP32 FOSTIPresence] <--(BLE)--> [FOSTIPresenceApp (Android)] <--(REST API)--> [fosti_presensi_api]
          |
          +----(Modem Seluler / HTTP)----> [fosti_presensi_api]
```

---

## ✨ Fitur Utama

- **Konektivitas Bluetooth (BLE):** Berkomunikasi secara _real-time_ dengan `FOSTIPresenceApp` untuk pengaturan perangkat dan pengiriman data presensi melalui `BluetoothManager`.
- **Konektivitas Modem Seluler:** Mendukung pengiriman data jaringan secara mandiri menggunakan modul modem melalui `ModemManager`.
- **Manajemen Data:** Penyimpanan dan pengelolaan struktur data melalui `DatabaseManager` serta struktur data ringan kustom (`ArrayList`, `HashMap`).
- **Antarmuka Layar Grafis:** Dilengkapi aset _bitmap_ terintegrasi untuk logo FOSTI, ikon aplikasi, ikon kartu identitas, dan ikon pengguna.

---

## 🛠 Arsitektur Modul & Tech Stack

- **Build System:** PlatformIO (`platformio.ini`)
- **Bahasa:** C/C++ (difomat menggunakan `.clang-format`)
- **Modul Internal (`lib/`):**
  - `BluetoothManager`: Pengelola koneksi, transmisi, dan _callback_ BLE.
  - `ModemManager`: Pengelola inisialisasi dan komunikasi jaringan modem seluler.
  - `DatabaseManager`: Pengelola penyimpanan, pencarian, dan sinkronisasi data.
  - `Collections`: Implementasi struktur data ringan (`ArrayList`, `HashMap`, `TypeTraits`) untuk efisiensi memori ESP32.

### Diagram Arsitektur

[![Architecture diagram of itzatha/fostipresence](https://gitdiagram.com/itzatha/fostipresence/diagram.png)](https://gitdiagram.com/itzatha/fostipresence?utm_source=readme&utm_medium=picture)

---

## 📂 Struktur Direktori

```text
fostipresence/
├── .vscode/
│   └── extensions.json           # Rekomendasi ekstensi VS Code (PlatformIO, C/C++)
├── include/
│   ├── appIconBitmaps.h          # Aset bitmap ikon aplikasi
│   ├── fostiLogoBitmaps.h        # Aset bitmap logo FOSTI
│   ├── idCardIconBitmaps.h       # Aset bitmap ikon kartu identitas
│   └── userIconBitmaps.h         # Aset bitmap ikon pengguna
├── lib/
│   ├── BluetoothManager/         # Modul komunikasi Bluetooth (BLE)
│   ├── Collections/              # Struktur data kustom (ArrayList, HashMap, TypeTraits)
│   ├── DatabaseManager/          # Modul manajemen data internal perangkat
│   └── ModemManager/             # Modul komunikasi modem seluler
├── src/
│   └── main.cpp                  # Entry point utama & orkestrasi alur perangkat
├── .clang-format                 # Standar format kode C/C++
├── .gitignore
├── LICENSE
├── platformio.ini                # Konfigurasi board ESP32, framework, & lib_deps
└── README.md
```

---

## 🧰 Perangkat Keras & Pinout

### 1. Modul Modem Seluler (UART)

| Pin Modem     | Pin ESP32             | Keterangan                                                   |
| :------------ | :-------------------- | :----------------------------------------------------------- |
| `VCC`         | `External 4V–5V (2A)` | Wajib catu daya eksternal (jangan ambil dari pin 3.3V ESP32) |
| `GND`         | `GND`                 | **Common Ground** (hubungkan GND ESP32 & Power Supply)       |
| `TX`          | `GPIO 26`             | Sambungkan TX Modem ke RX ESP32 (silang)                     |
| `RX`          | `GPIO 25`             | Sambungkan RX Modem ke TX ESP32 (silang)                     |
| `RST` / `PWR` | -                     | _(Opsional)_ Kontrol reset/power modem                       |

### 2. Modul RFID MFRC522 (SPI)

| Pin Modem  | Pin ESP32 | Keterangan                                    |
| :--------- | :-------- | :-------------------------------------------- |
| `3.3v`     | `3.3v`    | Tegangan kerja 3.3V (jangan sambungkan ke 5V) |
| `GND`      | `GND`     | **Common Ground** (hubungkan GND ESP32)       |
| `SDA (SS)` | `GPIO 5`  | Chip Select khusus RFID                       |
| `SCK`      | `GPIO 18` | Shared SPI Clock                              |
| `MOSI`     | `GPIO 23` | Shared SPI MOSI                               |
| `MISO`     | `GPIO 19` | Shared SPI MISO                               |
| `RST`      | `GPIO 21` | _(Opsional)_ Kontrol reset rfid               |

### 3. Bluetooth Low Energy (BLE)

| Pin Modem | Pin ESP32 | Keterangan                                             |
| :-------- | :-------- | :----------------------------------------------------- |
| `3.3v`    | `3.3v`    | Tegangan kerja 3.3V (jangan sambungkan ke 5V)          |
| `GND`     | `GND`     | **Common Ground** (hubungkan GND ESP32 & Power Supply) |
| `TX`      | `GPIO 33` | Sambungkan TX Modem ke RX ESP32 (silang)               |
| `RX`      | `GPIO 27` | Sambungkan RX Modem ke TX ESP32 (silang)               |
| `RST`     | -         | _(Opsional)_ Kontrol reset bluetooth (BLE)             |

### 4. LCD OLED 172x320 (SPI)

| Pin Modem | Pin ESP32 | Keterangan                                    |
| :-------- | :-------- | :-------------------------------------------- |
| `3.3v`    | `3.3v`    | Tegangan kerja 3.3V (jangan sambungkan ke 5V) |
| `GND`     | `GND`     | **Common Ground** (hubungkan GND ESP32)       |
| `MOSI`    | `GPIO 2`  | Shared SPI MOSI                               |
| `SCLK`    | `GPIO 15` | Shared SPI Clock                              |
| `CS`      | `GPIO 4`  | Chip Select khusus OLED                       |
| `DC`      | `GPIO 22` | Pin kendali perintah data                     |
| `RST`     | `GPIO 17` | _(Opsional)_ Kontrol reset lcd oled           |

---

## 📋 Prasyarat

- [Visual Studio Code](https://code.visualstudio.com/) dengan ekstensi [PlatformIO IDE](https://platformio.org/) (lihat `.vscode/extensions.json`).
- Driver USB-to-UART (`CP210x` atau `CH340`) sesuai _board_ ESP32 yang digunakan.
- Kabel USB data yang mendukung transfer data.

---

## 🚀 Instalasi, Build, & Flashing

### 1. Kloning Repositori

```bash
git clone https://github.com/itzatha/fostipresence.git
cd fostipresence
```

### 2. Konfigurasi Proyek

Pastikan seluruh dependensi pada `platformio.ini` terunduh otomatis saat proyek dibuka di VS Code / PlatformIO. Jika terdapat kredensial jaringan atau alamat _endpoint_ API, sesuaikan sebelum proses kompilasi.

### 3. Build & Upload Firmware

Hubungkan ESP32 ke komputer, lalu jalankan perintah berikut melalui terminal PlatformIO:

```bash
# Kompilasi firmware
pio run

# Upload firmware ke ESP32
pio run --target upload

# Pantau log serial dari ESP32
pio device monitor
```

> ⚠️ **Tips Flashing:** Jika muncul pesan `Failed to connect to ESP32`, tekan dan tahan tombol **BOOT** pada _board_ ESP32 saat proses _connecting_ berlangsung.

---

## 🤝 Kontribusi

Kontribusi sangat kami hargai! Jika Anda ingin menambahkan modul baru di `lib/`, memperbarui aset _bitmap_, atau memperbaiki bug pada _firmware_, silakan baca panduan lengkap mengenai alur _branching_, standar `.clang-format`, dan **peta penempatan file** di [CONTRIBUTING.md](CONTRIBUTING.md).

---

## 📄 Lisensi

Proyek ini dilisensikan di bawah ketentuan yang tercantum pada file [LICENSE](LICENSE).
