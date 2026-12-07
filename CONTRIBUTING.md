# 🤝 Panduan Kontribusi — FOSTIPresence (IoT ESP32)

Terima kasih telah berkontribusi pada pengembangan _firmware_ **FOSTIPresence**! Panduan ini dibuat agar kode C/C++ pada ESP32 tetap terstruktur, hemat memori, dan mudah dipelihara.

---

## 📑 Daftar Isi

- [Alur Kerja Kontribusi (Git Flow)](#-alur-kerja-kontribusi-git-flow)
- [Panduan Penempatan File (PlatformIO)](#-panduan-penempatan-file-platformio)
- [Standar Penulisan Kode C/C++](#-standar-penulisan-kode-cc)
- [Format Pesan Commit](#-format-pesan-commit)
- [Checklist Sebelum Pull Request](#-checklist-sebelum-pull-request)

---

## 🔀 Alur Kerja Kontribusi (Git Flow)

1. **Fork** repositori ini (jika kontributor eksternal) atau buat _branch_ baru dari `main`.
2. Gunakan penamaan _branch_ yang deskriptif:
   - Fitur baru: `feat/nama-fitur` (contoh: `feat/modem-auto-retry`)
   - Perbaikan bug: `fix/nama-bug` (contoh: `fix/ble-buffer-overflow`)
   - Refactoring: `refactor/nama-modul` (contoh: `refactor/split-main-loop`)
   - Dokumentasi: `docs/nama-dokumen`
3. Ajukan **Pull Request (PR)** dengan penjelasan perubahan, hasil uji di perangkat fisik ESP32 (jika relevan), serta log _Serial Monitor_.

---

## 📂 Panduan Penempatan File (PlatformIO)

Gunakan panduan berikut saat menambahkan kode, _library_, atau aset baru:

| Kebutuhan Kontribusi                                 | Lokasi Folder / File | Aturan & Catatan                                                                                                              |
| :--------------------------------------------------- | :------------------- | :---------------------------------------------------------------------------------------------------------------------------- |
| **Modul / Manager baru** (sensor, display, jaringan) | `lib/<NamaModul>/`   | Pisahkan deklarasi (`.h`) dan implementasi (`.cpp`), mengikuti pola `BluetoothManager`, `ModemManager`, dan `DatabaseManager` |
| **Struktur data ringan / utilitas template**         | `lib/Collections/`   | Gunakan file _header-only_ (`.h`) seperti `ArrayList.h` dan `HashMap.h`                                                       |
| **Aset grafis / Bitmap layar**                       | `include/`           | Gunakan penamaan `*Bitmaps.h` dan pastikan array disimpan di `PROGMEM` agar tidak membebani RAM ESP32                         |
| **Orkestrasi utama (`setup()` & `loop()`)**          | `src/main.cpp`       | Hindari menumpuk logika baru yang panjang di `main.cpp` (~53 KB); delegasikan logika kompleks ke modul di `lib/`              |
| **Library pihak ketiga & konfigurasi board**         | `platformio.ini`     | Tambahkan dependensi eksternal pada bagian `lib_deps` dengan versi yang jelas                                                 |
| **Unit test (opsional)**                             | `test/`              | Gunakan _framework_ Unity bawaan PlatformIO (`pio test`)                                                                      |

---

## 📏 Standar Penulisan Kode C/C++

- **Formatting Wajib:** Repositori ini sudah dilengkapi file `.clang-format`. Pastikan Anda memformat seluruh file `.h` dan `.cpp` yang diubah menggunakan _Clang-Format_ sebelum melakukan _commit_.
- **Manajemen Memori ESP32:**
  - Hindari alokasi memori dinamis (`new`/`malloc`) yang berlebihan di dalam `loop()` untuk mencegah fragmentasi _heap_.
  - Simpan data konstan berukuran besar (seperti _bitmap_ dan _string_ statis) di memori Flash (`PROGMEM` / `const`).
- **Keamanan Kredensial:** Jangan pernah melakukan _commit_ kredensial Wi-Fi, APN privat, atau _API Key_ produksi ke dalam repositori.

---

## 💬 Format Pesan Commit

Gunakan standar **[Conventional Commits](https://www.conventionalcommits.org/)**:

```text
<tipe>(<lingkup opsional>): <deskripsi singkat>
```

Contoh:

- `feat(modem): tambah mekanisme reconnect otomatis saat sinyal hilang`
- `fix(ble): perbaiki parsing payload panjang dari aplikasi mobile`
- `refactor(db): optimasi penggunaan RAM pada DatabaseManager`
- `docs: perbarui panduan instalasi PlatformIO`

---

## ✅ Checklist Sebelum Pull Request

- [ ] Kode sudah ditempatkan sesuai [Panduan Penempatan File](#-panduan-penempatan-file-platformio).
- [ ] Kode sudah diformat sesuai aturan `.clang-format`.
- [ ] Proyek berhasil dikompilasi tanpa _error_ (`pio run`).
- [ ] Tidak ada kredensial sensitif yang ikut ter-_commit_.
- [ ] Perubahan telah diuji langsung pada perangkat ESP32 (jika menyentuh fungsionalitas _hardware_).
