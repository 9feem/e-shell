# E-Shell: Embedded CLI Operating System & Extensible Microkernel Runtime

[![Target](https://img.shields.io/badge/Platform-ESP32--DevKit--V1-blue.svg)](https://www.espressif.com/)
[![Version](https://img.shields.io/badge/Version-1.0.0-success.svg)](CMakeLists.txt)
[![Memory Leak](https://img.shields.io/badge/Memory%20Leak-0%20bytes%20Delta-brightgreen.svg)](test_core_stress.ps1)
[![Chaos Testing](https://img.shields.io/badge/Chaos%20Stress%20Test-6%2F6%20PASSED-brightgreen.svg)](test_chaos_brutal.ps1)
[![License](https://img.shields.io/badge/License-MIT-lightgrey.svg)](LICENSE)

**Document ID:** ES-SRS-001  
**Developer:** LUFFI.H  
**Target Hardware:** ESP32 DevKit V1 (ESP32-D0WD-V3, Dual-Core Xtensa LX6 @ 240MHz, 4MB Flash)  
**Specification & Manual:** [E-Shell_Manual_v1.0.0.pdf](E-Shell_Manual_v1.0.0.pdf)

---

## 1. Overview

**E-Shell** is a commercial-grade, ultra-lightweight Embedded CLI Operating System and Extensible Microkernel Runtime designed for the ESP32 family. It transforms microcontrollers from unobservable black boxes into interactive, self-diagnostic computers with Unix-like command execution over USB Serial (115200 8-N-1) and high-speed Web Terminal (`http://<ip>`).

### Production System Metrics
- **Dynamic Free Heap:** `~212 KB` (Internal SRAM free: `~263 KB`, Largest Free Block: `~110 KB`)
- **Static RAM Footprint:** `37.7 KB` (Only `11.5%` of 320 KB SRAM)
- **Firmware Size:** `847 KB` (`56.2%` of 1.47 MB OTA App partition; leaves over `3 MB` Flash free)
- **Memory Leak Rate:** **0-byte delta** across continuous stress testing and fuzzing loops
- **Task Scheduling:** FreeRTOS Preemptive Dual-Core (Core 0: Network & Web Server, Core 1: Interactive Shell)
- **Safety Lock:** Kernel-level write protection guarding NVS configuration and SPIFFS flash storage

---

## 2. Key Architectural Features

- **Zero-Allocation Tokenizer & In-Place Parser:** Safe in-place argument parsing supporting escaped quotes (`"..."`, `'...'`) without heap fragmentation.
- **Dynamic Configuration Engine (NVS):** Zero hardcoded credentials. Baud rates, Wi-Fi keys, safety passwords, and system parameters persist dynamically in NVS.
- **Hardware Peripherals Engine:** Multi-mode GPIO control (Digital I/O & 5kHz LEDC PWM), 12-bit ADC voltage reading, and on-die junction temperature telemetry.
- **POSIX-like Flash File System (SPIFFS):** Real flash storage mounted at `/fs` with file management (`ls`, `cat`, `touch`, `write`, `append`, `rm`, `format`, `df`).
- **Batch Automation & Script Engine:** Line-by-line script execution (`run /fs/init.esh`) with cycle detection preventing circular stack overflows.
- **Full-Featured Web Console:** HTML5/Modern JS terminal with live ANSI color rendering, token authentication, and keyboard history navigation (`↑` / `↓`).
- **Safety Lock (Write Protection):** Prevents accidental modifications or deletions of critical NVS settings and storage files until unlocked with password.

---

## 3. Command Reference Table (25+ Commands & Aliases)

| Category | Command | Alias | Syntax | Description |
| :--- | :--- | :--- | :--- | :--- |
| **System Core** | `help` | `?` | `help [cmd]` | Display available command index and syntax help |
| | `clear` | `cls` | `clear` | Clear terminal screen using ANSI escape sequences |
| | `version` | - | `version` | Show E-Shell build version, IDF version, and chip revision |
| | `uptime` | - | `uptime` | Display system runtime since boot (Hours, Minutes, Seconds) |
| | `reboot` | `reset` | `reboot` | Perform clean software CPU reset |
| | `echo` | - | `echo <text>` | Echo text to standard output |
| | `memory` | `free` | `free` | Display Heap statistics, Min Ever Free Heap, and SRAM |
| | `tasks` | `ps` | `ps` | Display FreeRTOS tasks table (State, Priority, Min Stack) |
| **Hardware I/O** | `gpio` | - | `gpio read <pin>`<br>`gpio write <pin> <0\|1>`<br>`gpio pwm <pin> <duty>` | Read/write GPIO pins or configure 5kHz PWM (0-255 duty) |
| | `adc` | - | `adc <pin>` | Read 12-bit ADC raw count (0-4095) and voltage (~mV) |
| | `temp` | - | `temp` | Read internal ESP32 junction temperature (°C and °F) |
| **Storage & Files** | `fsinfo` | `df` | `df` | Display SPIFFS total, used, and free storage bytes |
| | `ls` | - | `ls [path]` | List files and byte sizes in SPIFFS storage (`/fs`) |
| | `cat` | - | `cat <file>` | Print contents of a text file to terminal |
| | `touch` | - | `touch <file>` | Create an empty 0-byte file (blocked when locked) |
| | `write` | - | `write <file> "<text>"` | Overwrite or create file with text (blocked when locked) |
| | `append` | - | `append <file> "<text>"` | Append text to end of file (blocked when locked) |
| | `rm` | - | `rm <file>` | Delete file from flash storage (blocked when locked) |
| | `format` | - | `format` | Format SPIFFS partition (blocked when locked) |
| | `exec` | `run` | `run <script_path>` | Execute batch script line-by-line |
| **Network & Sync** | `wifi` | - | `wifi scan`<br>`wifi connect <ssid> [pass]`<br>`wifi status`<br>`wifi disconnect`<br>`wifi clear` | Scan, connect, and manage Wi-Fi connections with NVS persistence |
| | `ifconfig` | `ip` | `ip` / `ifconfig` | Display network interface details, IP, Gateway, and Web Console URL |
| | `ping` | - | `ping <host> [count]` | Send ICMP Echo packets, report latency and packet loss |
| **Safety & Config** | `lock` | - | `lock [status]` | Enable write-protection on NVS and SPIFFS |
| | `unlock` | - | `unlock <password>` | Disable write-protection (default password: `admin`) |
| | `config` | - | `config get <key>`<br>`config set <key> <val>`<br>`config delete <key>` | Read or modify persistent NVS configuration |

---

## 4. Verification & Stress Testing Audits

E-Shell has undergone rigorous physical hardware testing on `COM4`:

### 1. Core Infrastructure Audit (`test_core_infrastructure.ps1`)
- **Result:** **7 / 7 PASSED** (Command parsing, safety lock enforcement, buffer boundaries, file I/O).

### 2. Memory Stability Stress Audit (`test_core_stress.ps1`)
- **Result:** **5 / 5 PASSED** with **0-byte memory leak delta** across 100 sustained execution loops.

### 3. Brutal Chaos & Torture Test (`test_chaos_brutal.ps1`)
- **Result:** **6 / 6 PASSED**
  1. *Buffer Overflow Assault:* 500-byte raw burst truncated safely without memory corruption.
  2. *Tokenizer Flood:* 60 arguments and unclosed quotes parsed cleanly.
  3. *Stack Bomb Protection:* Circular self-referencing scripts detected and aborted immediately, preventing stack overflow.
  4. *Storage Thrashing:* 10 files rapidly created, appended, listed, and deleted with zero errors.
  5. *Fault Tolerant Peripherals:* Invalid pins (`adc 99`, `gpio 99`) and unreachable ping destinations handled gracefully with non-blocking timeouts.
  6. *REST API Hammering:* 50 rapid HTTP requests survived without dropping console responsiveness.

---

## 5. Portability & Flashing to Other ESP32 Boards

E-Shell is architected for maximum portability across the Espressif ecosystem:

### Compatible Boards
- **ESP32 DevKit V1 / NodeMCU-32S / DOIT ESP32** (Tested Default)
- **ESP32-WROOM-32 / ESP32-WROVER** modules
- **ESP32-S3 / ESP32-C3** (Adjust board and pin mappings in `platformio.ini`)

### Flashing to a Different Board
In `platformio.ini`:
```ini
[env:my_esp32_board]
platform = espressif32
board = esp32dev            ; Or esp32-s3-devkitc-1, esp32-c3-devkitm-1, etc.
framework = espidf
monitor_speed = 115200
upload_port = COM4          ; Change to your detected COM port or /dev/ttyUSB0
```

Compile and flash:
```bash
# Build firmware
pio run

# Upload to target board
pio run -t upload

# Monitor serial console
pio device monitor -b 115200
```

---

## 6. Getting Started

### 1. Serial Console
Connect via USB Serial at **115200 baud, 8-N-1**. Type `help` or `?` to start.

### 2. Web Console
Connect to Wi-Fi:
```bash
esh:/$ wifi connect MyWiFi password123
```
Open your browser to the displayed IP (e.g. `http://192.168.1.10`), login with `admin`, and enjoy the interactive browser terminal with Arrow Key history cycling!

---

## 7. License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
