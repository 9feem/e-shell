# E-Shell: Embedded CLI Operating System & Microkernel Runtime for ESP32

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32%20DevKit%20V1-blue.svg?style=for-the-badge&logo=espressif" alt="ESP32">
  <img src="https://img.shields.io/badge/Framework-ESP--IDF%20%7C%20FreeRTOS-red.svg?style=for-the-badge" alt="ESP-IDF">
  <a href="https://github.com/9feem/e-shell/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/9feem/e-shell/build.yml?branch=main&style=for-the-badge&logo=githubactions&label=CI%20Build" alt="CI Build"></a>
  <img src="https://img.shields.io/badge/Memory%20Leak-0%20Bytes%20Delta-brightgreen.svg?style=for-the-badge" alt="Zero Leak">
  <img src="https://img.shields.io/badge/Flash%20Footprint-~20%25-orange.svg?style=for-the-badge" alt="Flash Usage">
  <img src="https://img.shields.io/badge/License-MIT-lightgrey.svg?style=for-the-badge" alt="License">
</p>

<p align="center">
  <b>A commercial-grade, ultra-lightweight Embedded CLI Operating System for ESP32 with Web Terminal, Hardware Telemetry, Safety Lock, and Zero-Allocation Architecture.</b><br>
  <i>เปลี่ยน ESP32 ให้เป็นระบบปฏิบัติการขนาดเล็ก สั่งงาน ตรวจสอบ และควบคุมฮาร์ดแวร์ได้ทันทีผ่าน Serial และ Web Browser โดยไม่ต้องแฟลชโค้ดใหม่</i>
</p>

```text
==================================================
  E-Shell v1.0.0 (Core Platform)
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

## ⚡ ทำไมต้องใช้ E-Shell? (Why E-Shell?)

| สิ่งที่ต้องทำ | แบบเดิม (Traditional ESP32) | เมื่อใช้ E-Shell ⚡ |
| :--- | :--- | :--- |
| **เปลี่ยนรหัส Wi-Fi หรือการตั้งค่า** | ต้องต่อสาย แก้โค้ด คอมไพล์ แล้วแฟลชใหม่ | พิมพ์ `wifi connect <ssid> <pass>` จบใน 2 วินาที |
| **ทดสอบเซนเซอร์ / สั่งงานขา GPIO** | ต้องเขียน Sketch ขึ้นมาทดสอบทีละขา | สั่ง `adc 34`, `gpio write 2 1`, `gpio pwm 2 128` ได้ทันที |
| **การตรวจสอบระบบนอกสถานที่** | ต้องเปิดกล่อง เสียบสายคอมพิวเตอร์ | หยิบมือถือต่อ Wi-Fi แล้วเปิด Web Terminal (`http://<ip>`) |
| **การทำงานอัตโนมัติ (Automation)** | ต้องเขียน Hardcoded Logic ในโค้ด | เขียนสคริปต์ลง Flash Storage แล้วสั่ง `run /fs/init.esh` |
| **การป้องกันระบบเสียหาย** | ไม่มี ใครเข้าถึงก็แก้ไขได้ | มี **Safety Lock (`lock` / `unlock`)** ป้องกันไฟล์และคอนฟิก |
| **การใช้ทรัพยากร** | โปรเจกต์ทั่วไปกินแรมและ Flash เยอะ | **กิน Flash เพียง ~20% และแรม ~11% (เหลือพื้นที่ว่าง >80%)** |

---

## 🚀 จุดเด่นสำคัญ (Key Features)

* **Dual-Console Architecture:** สั่งการได้ 2 ช่องทางพร้อมกัน ทั้ง **USB Serial Terminal (115200 8N1)** และ **Web Browser Console (HTTP)**
* **Web Terminal UX:** หน้าเว็บสไตล์ Linux TTY มีระบบ Session Token ป้องกัน และรองรับปุ่มลูกศร `↑` / `↓` ดึงประวัติคำสั่งย้อนหลัง
* **Zero-Leak Memory Stability:** ผ่านการทดสอบ Stress Test 100 รอบ มีอัตรา Memory Leak Delta เป็น **0 bytes** คงที่สมบูรณ์
* **Stack Bomb & Recursion Guard:** ระบบตรวจจับการรันสคริปต์วนลูปอัตโนมัติ (Circular Execution Protection) ป้องกันบอร์ด Crash หรือ Reboot
* **Live Hardware Telemetry:** อ่านค่าอุณหภูมิ Junction (`temp`), วัดแรงดันไฟฟ้า 12-bit (`adc`), สร้าง PWM 5kHz (`gpio pwm`)
* **Flash Storage (SPIFFS):** พื้นที่เก็บข้อมูลในตัวเกือบ 1 MB จัดการไฟล์ POSIX (`ls`, `cat`, `touch`, `write`, `rm`, `df`)
* **Extensible Microkernel:** มี Command Registry เพิ่มคำสั่งภาษา C++ ของคุณเองได้ง่ายๆ โดยไม่ต้องแก้ไข Kernel หลัก

---

## 📦 การติดตั้งและแฟลชลงบอร์ด (Installation & Quick Start)

### ความต้องการของระบบ (Prerequisites)
* บอร์ด **ESP32** ทุกรุ่น (ESP32 DevKit, NodeMCU-32S, ESP32-WROOM-32, ESP32-S3, ESP32-C3)
* ติดตั้ง **[PlatformIO](https://platformio.org/)** (แนะนำผ่าน VS Code Extension หรือ CLI)

### 3 ขั้นตอนเริ่มต้นใช้งาน (3-Step Quick Start)

#### 1. Clone Repository
```bash
git clone https://github.com/9feem/e-shell.git
cd e-shell
```

#### 2. ตั้งค่าพอร์ตใน `platformio.ini`
เปิดไฟล์ `platformio.ini` แล้วระบุพอร์ตของบอร์ดคุณ:
```ini
[env:esp32dev]
platform = espressif32
board = esp32doit-devkit-v1
framework = espidf
monitor_speed = 115200
upload_port = COM4          ; เปลี่ยนเป็นพอร์ตของคุณ (เช่น COM3, COM4 หรือ /dev/ttyUSB0)
```

> **เคล็ดลับสำหรับการลงบอร์ดรุ่นอื่น:**  
> เปลี่ยนค่า `board` ให้ตรงกับบอร์ดที่ใช้งาน เช่น `board = esp32dev` หรือ `board = esp32-s3-devkitc-1`

#### 3. คอมไพล์และแฟลชลงบอร์ด
```bash
# คอมไพล์และอัปโหลดเฟิร์มแวร์ลงบอร์ด
pio run -t upload

# เปิด Serial Terminal
pio device monitor -b 115200
```

---

## 💻 คู่มือการใช้งาน (How to Use)

### 1. ใช้งานผ่าน Serial Terminal (USB Cable)
เปิดโปรแกรม Serial (เช่น PuTTY, Tera Term, หรือ PlatformIO Monitor) ที่ความเร็ว **115200 baud, 8-N-1** แล้วกด Enter จะเข้าสู่ Shell ทันที

### 2. ใช้งานผ่าน Web Console (Wi-Fi)
1. สั่งเชื่อมต่อ Wi-Fi ผ่านทาง Serial Terminal:
   ```bash
   esh:/$ wifi connect ชื่อไวไฟ รหัสผ่าน
   ```
2. ตรวจสอบ IP ด้วยคำสั่ง `ip`:
   ```bash
   esh:/$ ip
   IP Address   : 192.168.1.10
   Web Console  : http://192.168.1.10
   ```
3. เปิดเบราว์เซอร์บนมือถือหรือโน้ตบุ๊ก เข้าไปที่ `http://192.168.1.10` กรอกรหัสผ่าน `admin` เพื่อใช้งาน Web Terminal เต็มรูปแบบ

---

## 📖 ตารางสรุปคำสั่งลัด (Command Cheat Sheet)

```bash
# ระบบทั่วไป & ดูสถานะ
help                    # แสดงรายชื่อคำสั่งทั้งหมด
version                 # ดูเวอร์ชันระบบและข้อมูลชิป
free                    # ตรวจสอบหน่วยความจำ Heap และ SRAM
ps                      # ดูรายชื่อและสถานะ FreeRTOS Tasks ทั้งหมด
uptime                  # แสดงระยะเวลาที่ระบบทำงานต่อเนื่อง
reboot                  # รีสตาร์ทไมโครคอนโทรลเลอร์

# ความปลอดภัย (Safety Lock)
lock                    # ล็อกระบบ ป้องกันการแก้ไขไฟล์และการตั้งค่า
unlock <password>       # ปลดล็อกระบบเพื่อแก้ไขไฟล์ (รหัสเริ่มต้น: admin)

# ควบคุมฮาร์ดแวร์
gpio write <pin> <0|1>  # เปิด/ปิด ขาสัญญาณดิจิทัล (เช่น gpio write 2 1)
gpio pwm <pin> <0-255>  # สร้างสัญญาณ PWM 5kHz (เช่น gpio pwm 2 128)
adc <pin>               # อ่านค่าแรงดันไฟฟ้าแอนะล็อก 12-bit (เช่น adc 34)
temp                    # อ่านอุณหภูมิซิลิคอนภายในตัวชิป ESP32

# จัดการไฟล์ & อัตโนมัติ (SPIFFS)
ls /fs                  # ดูรายชื่อไฟล์ทั้งหมดบนบอร์ด
touch <file>            # สร้างไฟล์เปล่าขนาด 0 bytes
write <file> "<text>"   # เขียนข้อความลงไฟล์
cat <file>              # อ่านข้อความในไฟล์ออกมาดู
rm <file>               # ลบไฟล์ออกจากบอร์ด
df                      # ดูพื้นที่ว่างของ Flash Storage
run <script_file>       # รันสคริปต์คำสั่งตามลำดับบรรทัด (เช่น run /fs/init.esh)

# เครือข่าย & อินเทอร์เน็ต
wifi scan               # สแกนหาคลื่น Wi-Fi
ip                      # ดูสถานะ Wi-Fi, IP และ Web URL
ping <host> [count]     # ทดสอบความเร็วเครือข่าย (เช่น ping 8.8.8.8 3)
```

---

## 🛠️ การต่อยอดสร้างคำสั่งใหม่ (Extensibility)

คุณสามารถเพิ่มคำสั่งใหม่ภาษา C++ เข้าสู่ระบบได้ใน 3 บรรทัด โดยไม่ต้องแตะต้องโค้ดแกนกลาง:

```cpp
#include "core/registry.hpp"
#include "core/output.hpp"

static int cmd_custom(int argc, char** argv) {
    eshell::print("Hello from custom E-Shell command!\r\n");
    return 0;
}

void register_my_command() {
    eshell::CommandRegistry::instance().register_command("mycmd", "My custom command", cmd_custom);
}
```

---

## 📄 ใบอนุญาต (License)

โปรเจกต์นี้เผยแพร่ภายใต้สัญญาอนุญาต **MIT License** สามารถนำไปประยุกต์ใช้งาน พัฒนาต่อ และใช้งานเชิงพาณิชย์ได้อย่างอิสระ ดูรายละเอียดที่ไฟล์ [LICENSE](LICENSE)

<p align="center">
  <b>Made with ❤️ for the Embedded & ESP32 Maker Community</b>
</p>
