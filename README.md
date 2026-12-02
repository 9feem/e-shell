# E-Shell: Embedded CLI Operating System & Microkernel Runtime for ESP32

[![Target](https://img.shields.io/badge/Platform-ESP32-000000.svg?style=flat-square)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-ESP--IDF%20%7C%20FreeRTOS-000000.svg?style=flat-square)](https://docs.espressif.com/)
[![CI Build](https://img.shields.io/github/actions/workflow/status/9feem/e-shell/build.yml?branch=main&style=flat-square&label=CI%20Build)](https://github.com/9feem/e-shell/actions/workflows/build.yml)
[![Memory Leak](https://img.shields.io/badge/Memory%20Leak-0%20Bytes%20Delta-000000.svg?style=flat-square)](tests/test_chaos_brutal.ps1)
[![License](https://img.shields.io/badge/License-MIT-000000.svg?style=flat-square)](LICENSE)

**Web Portal & One-Click Installer:** https://9feem.github.io/e-shell/ | **Direct Installer:** https://9feem.github.io/e-shell/installer/

A commercial-grade, ultra-lightweight Embedded CLI Operating System and Microkernel Runtime for the ESP32 family. It transforms microcontrollers into interactive, observable systems with real-time command execution over USB Serial and HTTP Web Terminal without requiring repeated firmware recompilation.

```text
==================================================
  E-Shell v1.0.1 (Core Platform)
  Target Platform : ESP32 DevKit V1 (Dual Core 240MHz)
  Type 'help' for a list of available commands.
==================================================

esh:/$ temp
ESP32 Internal Temperature: 53.3 C / 128 F

esh:/$ gpio pwm 2 128
GPIO 2 PWM configured: duty 128/255 (50.2% at 5kHz)

esh:/$ ping 8.8.8.8 3
3 packets transmitted, 3 received, 0% packet loss, time 65 ms
```

---

## 1. Overview & Comparison

| Operation | Traditional ESP32 Firmware | E-Shell Runtime |
| :--- | :--- | :--- |
| Network & Wi-Fi configuration | Hardcode in sketch, recompile, and re-flash | Execute `wifi connect <ssid> <pass>` at runtime (2 seconds) |
| Peripheral & Pin testing | Write test loop and re-flash | Run `gpio write`, `gpio pwm`, or `adc` directly from shell |
| Field diagnostics | Physical USB connection only | Remote Web Terminal access over Wi-Fi (`http://<ip>`) |
| Batch automation | State machine hardcoding | Execute file scripts (`run /fs/init.esh`) |
| Accidental modification | No protection | Kernel Safety Lock (`lock` / `unlock`) guarding NVS, Wi-Fi, and Flash |
| Resource consumption | Heavy framework overhead | App Flash ~56% (853 KB in 1.5MB OTA partition), Static RAM ~12% |

---

## 2. Key Architecture & Features

* **Dual-Console Architecture:** Concurrent execution via USB Serial Terminal (115200 8N1) and HTTP Web Terminal.
* **Web Terminal Security:** Authenticated REST API (`/api/cmd`, `/api/login`, `/ota`) with session tokens and header verification (`X-Auth-Token`).
* **Circular Command History:** Multi-level ring buffer supporting bash-like history browsing via Arrow Up / Arrow Down.
* **Hardware Pin Safety:** Automatic boundary checking, rejection of input-only pins (GPIO 34-39) on output modes, and prohibition of internal SPI Flash pins (GPIO 6-11).
* **Calibrated ADC & Telemetry:** eFuse line-fitting voltage calibration (`adc`), junction temperature monitoring (`temp`), 5kHz LEDC PWM generator (`gpio pwm`).
* **Zero-Leak Memory Architecture:** 0-byte memory leak delta across sustained stress loops and fuzzing.
* **Stack Bomb & Recursion Guard:** Call-stack cycle detection preventing infinite self-executing script crashes.
* **POSIX-like Flash Storage:** Persistent SPIFFS storage mounted at `/fs` (`ls`, `cat`, `touch`, `write`, `rm`, `df`).
* **Extensible Microkernel:** Clean Command Registry allowing modular C++ command extensions without kernel modification.

---

## 3. Installation & Flashing

### Prerequisites
* ESP32 Development Board (ESP32 DevKit V1, NodeMCU-32S, ESP32-WROOM-32, ESP32-S3, ESP32-C3)
* [PlatformIO Core](https://platformio.org/) or PlatformIO IDE extension

### Quick Start

#### 1. Clone Repository
```bash
git clone https://github.com/9feem/e-shell.git
cd e-shell
```

#### 2. Configure Port in platformio.ini
```ini
[env:esp32dev]
platform = espressif32
board = esp32doit-devkit-v1
framework = espidf
monitor_speed = 115200
upload_port = COM4          ; Set to your device port (e.g., COM3, COM4, or /dev/ttyUSB0)
```

> For other ESP32 variants, update the `board` field (e.g., `board = esp32dev` or `board = esp32-s3-devkitc-1`).

#### 3. Compile & Upload
```bash
# Compile and flash to board
pio run -t upload

# Start serial monitor
pio device monitor -b 115200
```

#### 4. Mobile & Browser Installation (Zero PC / Single Binary)
For smartphone installation (Android with USB-OTG) or browser-based flashing:
* **Web Installer:** Open `docs/installer/index.html` in Chrome/Edge on Desktop or Android and click Install.
* **Merged Binary:** Generate a consolidated image via `python tools/merge_firmware.py` (or `.\tools\merge_firmware.ps1`) to produce `e-shell-v1.0.1-merged.bin`. Flash to offset `0x0000` using any mobile flash tool (e.g., ESP32 Flasher app).

---

## 4. Usage Guide

### Serial Terminal (USB Cable)
Connect using any terminal emulator (PuTTY, Tera Term, screen, or PlatformIO Monitor) at **115200 baud, 8-N-1**. Press Enter to display the shell prompt.

### Web Console (Wi-Fi)
1. Connect to Wi-Fi via Serial CLI:
   ```bash
   esh:/$ wifi connect <SSID> <PASSWORD>
   ```
2. Verify assigned IP address:
   ```bash
   esh:/$ ip
   IP Address   : 192.168.1.10
   Web Console  : http://192.168.1.10
   ```
3. Open a web browser to `http://<ip>`, enter system password (default: `admin`), and access the live Web Terminal.

---

## 5. Command Reference

```bash
# System & Diagnostics
help [command]          # List all available commands or syntax for a command (alias: ?)
version                 # Display firmware build, IDF version, and chip revision
system                  # Display device hardware, CPU cores, flash size, and MAC
free                    # Show dynamic Heap statistics, Min Ever Free, and SRAM (alias: memory)
ps                      # Display FreeRTOS tasks table (State, Priority, Min Stack) (alias: tasks)
uptime                  # Display system runtime since boot
time                    # Display real-time clock and NTP synchronization status
echo <text>             # Print supplied text to terminal
clear                   # Clear terminal display (alias: cls)
reboot                  # Perform clean software CPU reset (alias: reset)

# Safety Lock & Configuration
lock                    # Enable write-protection (prompt: esh:/$ in green)
unlock <password>       # Disable write-protection (prompt: esh:/# in red; default: admin)
passwd <new_password>   # Change unified system and web console password (requires unlock)
config get <key>        # Retrieve stored persistent configuration from NVS
config set <key> <val>  # Store persistent configuration in NVS (requires unlock)
config list             # List persistent configuration keys in NVS (sensitive keys masked)
config del <key>        # Delete configuration key from NVS (alias: config delete, requires unlock)

# Hardware Control & Peripherals
gpio write <pin> <0|1>  # Set digital GPIO output (protected against input-only & flash pins)
gpio read <pin>         # Read digital GPIO input level
gpio toggle <pin>       # Toggle digital GPIO output level
gpio pwm <pin> <0-255>  # Configure 5kHz hardware PWM duty cycle on pin
gpio pwm <pin> stop     # Stop PWM generation and release channel
adc <pin>               # Read 12-bit ADC raw value and calibrated voltage
temp                    # Read on-die junction temperature sensor
i2c scan [sda] [scl]    # Scan I2C bus addresses (default SDA=21, SCL=22)

# Storage & Scripting (SPIFFS at /fs)
ls [path]               # List files in directory (default: /fs)
touch <file>            # Create an empty 0-byte file (requires unlock)
write <file> "<text>"   # Write or overwrite text file (requires unlock)
append <file> "<text>"  # Append text to existing file (requires unlock)
cat <file>              # Print file contents to terminal
rm <file>               # Delete file from storage (requires unlock)
format                  # Format and wipe flash storage partition (requires unlock)
df                      # Display flash disk usage and free space (alias: fsinfo)
run <script_file>       # Execute batch script line-by-line (alias: exec)

# Network
wifi scan               # Scan nearby 2.4 GHz Wi-Fi access points
wifi connect <s|p>      # Connect to Wi-Fi and save credentials (requires unlock)
wifi status             # Display Wi-Fi connection parameters
wifi disconnect         # Disconnect from active Wi-Fi network
wifi clear              # Clear saved Wi-Fi credentials from NVS (requires unlock)
wifi ap [ssid] [pass]   # Start SoftAP hotspot (default: EShell-AP, IP: 192.168.4.1)
wifi ap stop            # Stop SoftAP hotspot
ip                      # Display interface status, IP, Gateway, and Web URL (alias: ifconfig)
ping <host> [count]     # Send ICMP echo requests and report latency statistics

# Custom User Extension (examples in main/user_app.cpp)
hello [name]            # User application custom greeting command
project                 # User application project information banner
```

---

## 6. Extending for Your Own Project

E-Shell cleanly separates the **OS Kernel (`components/eshell/`)** from your **Application (`main/`)**. You never need to touch the kernel files.

### Project Layout
* `components/eshell/` : E-Shell Microkernel & OS subsystems (untouchable OS layer).
* `main/user_app.cpp`  : **Write your project code here!** (Register commands, tasks, sensor drivers).
* `main/user_app.hpp`  : User application declarations.
* `main/main.cpp`      : System entrypoint calling `eshell::init()`, `user_app_init()`, and `eshell::start()`.
* `docs/`              : Manuals (`E-Shell_Manual_v1.0.1.pdf`), presentation slides, and Web Installer (`docs/installer/`).
* `tests/`             : Automated hardware audit, stress, and chaos test scripts.
* `tools/`             : Binary merger and documentation build scripts.
* `examples/`          : Extension templates and `.esh` batch diagnostics scripts.

### Example: Adding a Custom Command in `main/user_app.cpp`
```cpp
#include "user_app.hpp"
#include "eshell.hpp"

static int cmd_custom(int argc, char** argv) {
    eshell::print("Custom project command executed.\r\n");
    return 0;
}

void user_app_init() {
    eshell::register_command("mycmd", "Command description", cmd_custom);
}
```

---

## 7. License

Distributed under the MIT License. See [LICENSE](LICENSE) for full terms.
