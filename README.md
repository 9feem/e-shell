# E-Shell: Embedded CLI Operating System for ESP32

[![Target](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://www.espressif.com/)
[![Version](https://img.shields.io/badge/Version-1.0.0-success.svg)](CMakeLists.txt)
[![License](https://img.shields.io/badge/License-MIT-lightgrey.svg)](LICENSE)

---

## 1. E-Shell คืออะไร? (What is E-Shell?)

**E-Shell** คือระบบปฏิบัติการและเคอร์เนลขนาดเล็ก (Embedded CLI Operating System & Microkernel Runtime) สำหรับไมโครคอนโทรลเลอร์ **ESP32**

ออกแบบมาเพื่อเปลี่ยนบอร์ด ESP32 ให้ทำงานเหมือนคอมพิวเตอร์ขนาดเล็กที่มีหน้าต่างคำสั่ง (Terminal) ให้คุณสั่งงาน, ควบคุมขาฮาร์ดแวร์, ตรวจสอบสถานะการทำงาน, จัดการไฟล์, และตั้งค่าเครือข่ายได้แบบเรียลไทม์ **โดยไม่ต้องเขียนโค้ดและไม่ต้องแฟลชบอร์ดใหม่ทุกครั้งที่ต้องการทดสอบหรือแก้ไขการตั้งค่า**

### จุดเด่นสำคัญ:
* **Interactive Dual-Console:** สั่งงานได้พร้อมกันทั้งทางสาย USB Serial (115200 8N1) และผ่านหน้าต่าง Web Browser (Web Terminal) บนมือถือหรือคอมพิวเตอร์
* **Live Hardware Control:** สั่งอ่านเซนเซอร์, วัดแรงดันไฟฟ้า (ADC), ควบคุมเปิด/ปิดขา และสร้างสัญญาณ PWM (หรี่ไฟ/ขับมอเตอร์) ได้ทันทีผ่านคำสั่ง
* **Flash File System (SPIFFS):** มีระบบไฟล์ในตัว สามารถสร้าง, เขียน, บันทึก และรันสคริปต์อัตโนมัติ (Batch Scripts) ได้
* **Safety Lock Protection:** ระบบล็อกความปลอดภัยระดับเคอร์เนล ป้องกันการเผลอแก้ไขหรือลบการตั้งค่าและไฟล์สำคัญโดยไม่ตั้งใจ
* **Ultra-Lightweight & Rock-Solid:** ใช้พื้นที่ Flash เพียง ~20% และแรมคงที่เพียง ~11% เหลือพื้นที่ว่างอีกกว่า 80% ให้คุณนำไปพัฒนาโปรเจกต์ต่อได้เต็มที่

---

## 2. วิธีการติดตั้งและแฟลชลงบอร์ด (Installation & Flashing)

### สิ่งที่ต้องเตรียม
1. บอร์ด **ESP32** (เช่น ESP32 DevKit V1, NodeMCU-32S, ESP32-WROOM-32 หรือรุ่นอื่นๆ)
2. สายเชื่อมต่อ Micro-USB หรือ Type-C
3. ติดตั้ง **[PlatformIO](https://platformio.org/)** (แนะนำผ่าน VS Code หรือ PlatformIO Core CLI) หรือ ESP-IDF

---

### ขั้นตอนการแฟลชเฟิร์มแวร์

#### 1. ดาวน์โหลดโค้ดโปรเจกต์
```bash
git clone https://github.com/9feem/e-shell.git
cd e-shell
```

#### 2. ตรวจสอบพอร์ตเชื่อมต่อ (COM Port)
เปิดไฟล์ `platformio.ini` และกำหนดพอร์ตให้ตรงกับเครื่องของคุณ:
```ini
[env:esp32dev]
platform = espressif32
board = esp32doit-devkit-v1
framework = espidf
monitor_speed = 115200
upload_port = COM4       ; เปลี่ยนเป็นพอร์ตของคุณ (เช่น COM3, COM4 หรือ /dev/ttyUSB0 บน Linux/Mac)
```

> **กรณีนำไปลงบอร์ด ESP32 รุ่นอื่น:**  
> คุณสามารถเปลี่ยนค่า `board` ใน `platformio.ini` ให้ตรงกับบอร์ดที่ใช้งานได้ทันที เช่น `esp32dev`, `esp32-s3-devkitc-1`, `esp32-c3-devkitm-1` เป็นต้น

#### 3. สั่งคอมไพล์และอัปโหลดลงบอร์ด
เปิด Terminal ในโฟลเดอร์โปรเจกต์แล้วรันคำสั่ง:
```bash
# คอมไพล์และอัปโหลดลงบอร์ดอัตโนมัติ
pio run -t upload

# เปิดหน้าต่าง Serial Monitor เพื่อเริ่มใช้งาน
pio device monitor -b 115200
```

---

## 3. วิธีการใช้งาน (How to Use)

### วิธีที่ 1: ใช้งานผ่าน Serial Terminal (USB Cable)
เชื่อมต่อผ่านโปรแกรม Serial เช่น **PuTTY**, **Tera Term**, หรือ **PlatformIO Monitor**:
* **Baud rate:** `115200`
* **Data bits:** `8`, **Stop bits:** `1`, **Parity:** `None`

เมื่อกด Enter จะพบกับหน้าต่างพร้อมใช้งาน:
```text
==================================================
  E-Shell v1.0.0 (Core Platform)      
  Developer       : LUFFI.H
  Target Platform : ESP32 DevKit V1
  Type 'help' for a list of available commands.
==================================================

esh:/$ 
```

---

### วิธีที่ 2: ใช้งานผ่าน Web Console (ผ่าน Wi-Fi)
1. สั่งเชื่อมต่อ Wi-Fi จากหน้า Serial Terminal:
   ```bash
   esh:/$ wifi connect ชื่อไวไฟ รหัสผ่าน
   ```
2. ระบบจะเชื่อมต่อและแสดงหมายเลข IP Address (เช่น `192.168.1.10`)
3. เปิด Web Browser บนคอมพิวเตอร์หรือมือถือที่อยู่ในวง Wi-Fi เดียวกัน แล้วเข้าไปที่:
   ```
   http://192.168.1.10
   ```
4. กรอกรหัสผ่านเข้าสู่ระบบ (รหัสเริ่มต้น: `admin`) เพื่อเข้าสู่ Web Terminal เต็มรูปแบบ (รองรับการกดปุ่มลูกศร `↑` / `↓` เพื่อเรียกดูประวัติคำสั่งย้อนหลัง)

---

## 4. สรุปคำสั่งพื้นฐานที่ใช้บ่อย (Quick Command Reference)

| หมวดหมู่ | คำสั่ง | ตัวอย่างการใช้งาน | หน้าที่ |
| :--- | :--- | :--- | :--- |
| **ช่วยเหลือ** | `help` หรือ `?` | `help` | แสดงรายชื่อคำสั่งทั้งหมด |
| **ระบบ** | `version` | `version` | ดูเวอร์ชันระบบและข้อมูลชิป |
| | `uptime` | `uptime` | ดูเวลาที่เปิดเครื่องมา |
| | `free` / `memory` | `free` | ดูการใช้งานหน่วยความจำ RAM / Heap |
| | `ps` / `tasks` | `ps` | ดูสถานะและตารางงาน FreeRTOS ทั้งหมด |
| | `reboot` | `reboot` | รีสตาร์ทบอร์ด |
| **ความปลอดภัย** | `lock` | `lock` | เปิดระบบล็อก ป้องกันการแก้ไขไฟล์และการตั้งค่า |
| | `unlock` | `unlock admin` | ปลดล็อกระบบเพื่อแก้ไขไฟล์ (รหัสเริ่มต้น: admin) |
| **ควบคุมขา I/O** | `gpio write` | `gpio write 2 1` | สั่งเปิดไฟ LED ขา GPIO 2 (1=ติด, 0=ดับ) |
| | `gpio pwm` | `gpio pwm 2 128` | สั่งสร้างสัญญาณ PWM ขา 2 ความถี่ 5kHz (duty 0-255) |
| | `adc` | `adc 34` | อ่านแรงดันไฟฟ้าแอนะล็อกขา GPIO 34 |
| | `temp` | `temp` | อ่านอุณหภูมิเซนเซอร์ภายในตัวชิป ESP32 (°C / °F) |
| **ระบบไฟล์** | `ls` | `ls /fs` | ดูรายชื่อไฟล์ทั้งหมดบนบอร์ด |
| | `touch` | `touch /fs/test.txt` | สร้างไฟล์เปล่า (ต้อง unlock ก่อน) |
| | `write` | `write /fs/note.txt "Hello"` | เขียนข้อความลงไฟล์ (ต้อง unlock ก่อน) |
| | `cat` | `cat /fs/note.txt` | อ่านข้อความในไฟล์ออกมาดู |
| | `rm` | `rm /fs/note.txt` | ลบไฟล์ (ต้อง unlock ก่อน) |
| | `df` | `df` | ตรวจสอบพื้นที่ว่างของ Flash Storage |
| | `run` / `exec` | `run /fs/init.esh` | รันสคริปต์คำสั่งตามลำดับบรรทัด |
| **เครือข่าย** | `wifi scan` | `wifi scan` | สแกนหาคลื่น Wi-Fi รอบตัว |
| | `ip` / `ifconfig` | `ip` | ดูสถานะเครือข่าย, IP และ URL เว็บคอนโซล |
| | `ping` | `ping 8.8.8.8 3` | ทดสอบความเร็วและเช็กการเชื่อมต่ออินเทอร์เน็ต |

---

## 5. สัญญาอนุญาต (License)

โปรเจกต์นี้เผยแพร่ภายใต้สัญญาอนุญาต **MIT License** - สามารถนำไปใช้งาน พัฒนาต่อ และประยุกต์ใช้ได้ทั้งในเชิงส่วนตัวและการค้า ดูรายละเอียดได้ที่ไฟล์ [LICENSE](LICENSE)
