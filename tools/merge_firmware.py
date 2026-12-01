#!/usr/bin/env python3
"""
E-Shell Merged Binary Generator
Consolidates bootloader, partitions, ota_data, and application firmware
into a single flashable binary image at offset 0x0000.
"""

import os
import sys
import subprocess

def find_esptool():
    # Common locations in PlatformIO environment
    possible_paths = [
        os.path.expanduser(r"~\.platformio\packages\tool-esptool\esptool.exe"),
        os.path.expanduser(r"~\.platformio\packages\tool-esptool\esptool.py"),
        "esptool.exe",
        "esptool.py"
    ]
    for p in possible_paths:
        if os.path.exists(p):
            return p
    return "esptool"

def main():
    repo_root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    build_dir = os.path.join(repo_root, ".pio", "build", "esp32dev")
    output_bin = os.path.join(repo_root, "e-shell-v1.0.1-merged.bin")

    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    ota_data = os.path.join(build_dir, "ota_data_initial.bin")
    firmware = os.path.join(build_dir, "firmware.bin")

    for f, name in [(bootloader, "Bootloader"), (partitions, "Partitions"), (ota_data, "OTA Data"), (firmware, "Firmware")]:
        if not os.path.exists(f):
            print(f"Error: {name} binary not found at '{f}'. Please run 'pio run' first.")
            sys.exit(1)

    esptool = find_esptool()
    cmd = [
        esptool,
        "--chip", "esp32",
        "merge_bin",
        "-o", output_bin,
        "--flash_mode", "dio",
        "--flash_freq", "40m",
        "--flash_size", "4MB",
        "0x1000", bootloader,
        "0x8000", partitions,
        "0xd000", ota_data,
        "0x10000", firmware
    ]

    print("=== Merging E-Shell Binaries ===")
    print(f"Target Output: {output_bin}")
    ret = subprocess.call(cmd)
    if ret == 0:
        size = os.path.getsize(output_bin)
        print(f"Success: Created {output_bin} ({size} bytes). Ready to flash at offset 0x0.")
    else:
        print(f"Error: Failed to merge binaries (code {ret}).")
        sys.exit(ret)

if __name__ == "__main__":
    main()
