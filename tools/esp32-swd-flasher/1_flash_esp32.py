#!/usr/bin/env python3
"""
1_flash_esp32.py - Compile and upload the ESP32 SWD Flasher bridge over USB.
Author: Kadir Mercan
"""
import sys
import os
import subprocess
import serial.tools.list_ports

def get_default_port():
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        return None
    for p in ports:
        desc = p.description.lower()
        if any(k in desc for k in ["ch340", "cp210", "uart", "usb-serial", "silicon labs", "ftdi"]):
            return p.device
    return ports[0].device

def main():
    print("=" * 55)
    print("  1. ESP32 SWD FLASHER PROGRAMMING TOOL")
    print("=" * 55)

    sketch_dir = os.path.abspath(os.path.dirname(__file__))

    port = sys.argv[1] if len(sys.argv) > 1 else get_default_port()
    if not port:
        print("[!] Enter the COM port connected to ESP32 (e.g. COM3): ", end="")
        port = input().strip()

    print(f"[*] Target Port : {port}")
    print(f"[*] Sketch Path : {sketch_dir}")

    print("\n[*] Step 1: Compiling ESP32 SWD flasher firmware with arduino-cli...")
    cmd_compile = ["arduino-cli", "compile", "--fqbn", "esp32:esp32:esp32", sketch_dir]
    ret = subprocess.run(cmd_compile)
    if ret.returncode != 0:
        print("\n[X] Error: ESP32 compilation failed!")
        sys.exit(1)

    print(f"\n[*] Step 2: Uploading to ESP32 ({port})...")
    cmd_upload = ["arduino-cli", "upload", "-p", port, "--fqbn", "esp32:esp32:esp32", sketch_dir]
    ret = subprocess.run(cmd_upload)
    if ret.returncode != 0:
        print(f"\n[X] Error: Upload failed on {port}.")
        sys.exit(1)

    print("\n" + "=" * 55)
    print(" [OK] ESP32 SWD Flasher is ready.")
    print(" Next: Run 2_flash_stm32.py to probe and flash the STM32 target.")
    print("=" * 55)

if __name__ == "__main__":
    main()
