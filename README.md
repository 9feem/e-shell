# E-Shell: Embedded CLI Operating System & Extensible Microkernel Runtime

[![Target](https://img.shields.io/badge/Platform-ESP32--DevKit--V1-blue.svg)](https://www.espressif.com/)
[![Version](https://img.shields.io/badge/Version-1.0.0-success.svg)](CMakeLists.txt)
[![Memory Leak](https://img.shields.io/badge/Memory%20Leak-0%20bytes%20Delta-brightgreen.svg)](test_core_stress.ps1)
[![License](https://img.shields.io/badge/License-MIT-lightgrey.svg)](LICENSE)

**Document ID:** ES-SRS-001  
**Developer:** LUFFI.H  
**Target Hardware:** ESP32 DevKit V1 (ESP32-D0WD-V3, Dual-Core Xtensa LX6 @ 240MHz, 4MB Flash)  
**Documentation:** [E-Shell_Manual_v1.0.0.pdf](E-Shell_Manual_v1.0.0.pdf)

---

## 1. Overview

**E-Shell** is a commercial-grade, ultra-lightweight Embedded CLI Operating System designed for the ESP32. It provides a Unix-like command-line environment over USB Serial (115200 8-N-1) and high-speed Web Terminal (`http://<ip>`), featuring an extensible microkernel runtime, dynamic non-volatile configuration (NVS), zero-heap tokenization, and dual-bank Over-The-Air (OTA) wireless flashing.

### Core Metrics (Production Build)
- **Free Dynamic Heap:** `~216 KB` (Internal SRAM free: `~264 KB`)
- **Firmware Size:** `825 KB` (54.8% of OTA slot, saving 131 KB Flash)
- **Memory Leak Delta:** `0 bytes` across sustained fuzzing and command stress tests
- **Stack Optimization:** Trimmed task footprints with Stack Canary & Task WDT protection

---

## 2. Key Features

- **Zero-Allocation Tokenizer & Shell Parser:** Safe in-place argument parsing supporting double quotes (`"..."`) and whitespace without dynamic heap allocations.
- **Dynamic Configuration Engine (NVS):** Zero hardcoded credentials or parameters. Custom prompt, baud rates, NTP servers, timezones, default I2C pins, and web passwords stored persistently in Flash NVS.
- **High-Performance Web Terminal:** Raw Linux TTY console interface (HTTP/1.1 REST) with asynchronous command execution and `/api/login` session protection.
- **Hardware Diagnostics & Control:** Single-pass I2C bus scanner with chip signature recognition, multi-channel GPIO control (Digital/PWM), ADC reading, and internal chip temperature sensors.
- **Persistent Flash File System (SPIFFS):** POSIX-like file management (`ls`, `cat`, `touch`, `write`, `rm`, `df`) and batch script execution (`run /fs/init.esh`).
- **Network & Diagnostics Suite:** Dual Wi-Fi station/AP manager, real-time ICMP ping client, and SNTP timezone synchronization.
- **Dual-Bank Wireless OTA:** High-availability partition scheme (`ota_0` / `ota_1` @ 1.47 MB each, 1 MB `storage`) enabling remote flashing without physical access.

---

## 3. Command Index (22 Commands)

| Category | Commands & Syntax | Description |
| :--- | :--- | :--- |
| **System Core** | `help`, `version`, `uptime`, `free`, `ps`, `clear`, `history`, `reboot` | Kernel info, task telemetry, stack high water marks, execution history, delayed reboot. |
| **Hardware I/O** | `gpio read <pin>`<br>`gpio write <pin> <0\|1>`<br>`gpio toggle <pin>`<br>`gpio pwm <pin> <duty>` | Multi-mode GPIO control with software PWM support. |
| | `adc <pin>` | Multi-channel 12-bit ADC voltage reading. |
| | `i2c scan [sda] [scl]` | Fast single-pass I2C bus device discovery with automatic chip ID detection. |
| | `temp` | Internal ESP32 junction temperature monitor (°C / °F). |
| **Storage & FS** | `ls [path]`, `cat <file>`, `touch <file>`, `write <file> "<text>"`, `rm <file>`, `df` | SPIFFS flash file operations and disk usage metrics. |
| | `run <script_path>` | Line-by-line E-Shell batch script execution engine. |
| **Network & Sync** | `wifi scan`<br>`wifi connect <ssid> [pass]`<br>`wifi status`<br>`wifi disconnect` | Wi-Fi Station & AP connection manager with NVS persistence. |
| | `ping <host> [count]` | Real-time ICMP network latency tester. |
| | `ntp sync [server]`, `ntp status` | Dynamic SNTP time synchronization and timezone formatting. |
| **Safety & Config** | `lock [status]`<br>`unlock <password>` | System write-protection lock to prevent accidental modification of NVS and storage. |
| | `config get <key>`<br>`config set <key> <val>`<br>`config list`<br>`config delete <key>` | Live runtime NVS configuration management (write actions require unlock). |

---

## 4. Hardware Connection & Getting Started

### 1. Serial Console (USB)
Connect the ESP32 DevKit V1 to your host machine:
* **Port:** Auto-detected (e.g., `COM4` on Windows / `/dev/ttyUSB0` on Linux)
* **Baud Rate:** `115200`
* **Data Bits:** `8`, **Stop Bits:** `1`, **Parity:** `None`
* **Flow Control:** `None`

### 2. Web Terminal (Wi-Fi)
1. In Serial CLI, connect to your local Wi-Fi:
   ```bash
   esh:/$ wifi connect MyWiFiRouter MyPassword
   ```
2. Note the assigned IP address (e.g. `192.168.1.12`).
3. Open any modern web browser and navigate to:
   ```
   http://192.168.1.12
   ```
4. Enter web password (default: `admin`) to access the full-screen Linux TTY terminal.

---

## 5. Build & Flash

### Prerequisites
* [PlatformIO Core](https://platformio.org/) or [ESP-IDF v5.x / v6.x](https://docs.espressif.com/projects/esp-idf/)
* Python 3.8+

### Compile & Flash via PlatformIO
```bash
# Build firmware
pio run

# Flash to board
pio run -t upload --upload-port COM4

# Open Serial Monitor
pio device monitor -b 115200
```

---

## 6. Extending with Custom Commands

E-Shell provides a unified registration macro. Adding a new command requires zero modifications to kernel core:

```cpp
#include "core/registry.hpp"
#include "core/output.hpp"

static int cmd_hello(int argc, char** argv) {
    esh::print("Hello from custom E-Shell command!\r\n");
    return 0;
}

void register_my_commands() {
    esh::CommandRegistry::get_instance().register_command({
        .name = "hello",
        .help = "Print greeting message",
        .handler = cmd_hello
    });
}
```

---

## 7. License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
