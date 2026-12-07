# 🤝 Contributing Guide — FOSTIPresence (IoT ESP32)

Thank you for contributing to the **FOSTIPresence** firmware! This guide ensures that the ESP32 C/C++ codebase remains well-structured, memory-efficient, and easy to maintain.

---

## 📑 Table of Contents

- [Contribution Workflow (Git Flow)](#-contribution-workflow-git-flow)
- [File Placement Guide (PlatformIO)](#-file-placement-guide-platformio)
- [C/C++ Coding Standards](#-cc-coding-standards)
- [Commit Message Format](#-commit-message-format)
- [Pull Request Checklist](#-pull-request-checklist)

---

## 🔀 Contribution Workflow (Git Flow)

1. **Fork** this repository (for external contributors) or create a new branch from `main`.
2. Use descriptive branch names:
   - New feature: `feat/feature-name` (e.g., `feat/modem-auto-retry`)
   - Bug fix: `fix/bug-name` (e.g., `fix/ble-buffer-overflow`)
   - Refactoring: `refactor/module-name` (e.g., `refactor/split-main-loop`)
   - Documentation: `docs/doc-name`
3. Open a **Pull Request (PR)** with a clear summary of your changes, physical ESP32 hardware test results (if applicable), and relevant _Serial Monitor_ logs.

---

## 📂 File Placement Guide (PlatformIO)

Use the following reference when adding new code, libraries, or assets:

| Contribution Type                                          | Target Folder / File  | Rules & Notes                                                                                                                            |
| :--------------------------------------------------------- | :-------------------- | :--------------------------------------------------------------------------------------------------------------------------------------- |
| **New Module / Manager** (sensor, display, network)  | `lib/<ModuleName>/` | Separate declarations (`.h`) and implementations (`.cpp`), following `BluetoothManager`, `ModemManager`, and `DatabaseManager` |
| **Lightweight data structures / template utilities** | `lib/Collections/`  | Use _header-only_ files (`.h`) such as `ArrayList.h` and `HashMap.h`                                                             |
| **Graphical assets / Display bitmaps**               | `include/`          | Use `*Bitmaps.h` naming and ensure arrays are stored in `PROGMEM` to avoid consuming ESP32 RAM                                       |
| **Main orchestration (`setup()` & `loop()`)**    | `src/main.cpp`      | Avoid piling long new logic into `main.cpp` (~53 KB); delegate complex logic to modules under `lib/`                                 |
| **Third-party libraries & board configuration**      | `platformio.ini`    | Add external dependencies under `lib_deps` with explicit versions                                                                      |
| **Unit tests (optional)**                            | `test/`             | Use PlatformIO's built-in Unity testing framework (`pio test`)                                                                         |

---

## 📏 C/C++ Coding Standards

- **Mandatory Formatting:** This repository includes a `.clang-format` file. Make sure all modified `.h` and `.cpp` files are formatted with _Clang-Format_ before committing.
- **ESP32 Memory Management:**
  - Avoid excessive dynamic memory allocation (`new`/`malloc`) inside `loop()` to prevent heap fragmentation.
  - Store large constant data (such as bitmaps and static strings) in Flash memory (`PROGMEM` / `const`).
- **Credential Security:** Never commit Wi-Fi credentials, private APNs, or production API keys to the repository.

---

## 💬 Commit Message Format

Follow the **[Conventional Commits](https://www.conventionalcommits.org/)** specification:

```text
<type>(<optional scope>): <short description>
```

Examples:

- `feat(modem): add automatic reconnect mechanism on signal loss`
- `fix(ble): fix long payload parsing from mobile app`
- `refactor(db): optimize RAM usage in DatabaseManager`
- `docs: update PlatformIO installation guide`

---

## ✅ Pull Request Checklist

- [ ] Code is placed according to the [File Placement Guide](#-file-placement-guide-platformio).
- [ ] Code is formatted according to `.clang-format` rules.
- [ ] The project compiles without errors (`pio run`).
- [ ] No sensitive credentials are committed.
- [ ] Changes have been tested directly on physical ESP32 hardware (when modifying hardware functionality).
