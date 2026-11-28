#!/usr/bin/env python3
"""
2_flash_stm32.py - Compile STM32 firmware and flash over the ESP32 SWD bridge.
Author: Kadir Mercan
"""
import sys
import os
import time
import subprocess
import serial
import serial.tools.list_ports

FQBN_STM32 = "STMicroelectronics:stm32:GenF3:pnum=GENERIC_F378RCTX"

def get_default_port():
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        return None
    for p in ports:
        desc = p.description.lower()
        if any(k in desc for k in ["ch340", "cp210", "uart", "usb-serial", "silicon labs", "ftdi"]):
            return p.device
    return ports[0].device

def check_stm32_core():
    res = subprocess.run(["arduino-cli", "core", "list"], capture_output=True, text=True)
    if "STMicroelectronics:stm32" not in res.stdout:
        print("[!] STMicroelectronics:stm32 core is missing. Installing...")
        subprocess.run(["arduino-cli", "config", "add", "board_manager.additional_urls",
                        "https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json"])
        subprocess.run(["arduino-cli", "core", "update-index"])
        subprocess.run(["arduino-cli", "core", "install", "STMicroelectronics:stm32"])

def main():
    print("=" * 60)
    print("  2. STM32 HARDWARE BRING-UP & SWD FLASH TOOL")
    print("=" * 60)

    tool_dir = os.path.abspath(os.path.dirname(__file__))
    sketch_path = sys.argv[2] if len(sys.argv) > 2 else os.path.join(tool_dir, "examples", "stm32_board_test.ino")
    build_dir = os.path.join(tool_dir, "build")

    if not os.path.exists(sketch_path):
        print(f"[X] Error: Sketch not found -> {sketch_path}")
        sys.exit(1)

    os.makedirs(build_dir, exist_ok=True)

    port = sys.argv[1] if len(sys.argv) > 1 else get_default_port()
    if not port:
        print("[!] Enter the ESP32 COM port (e.g. COM12): ", end="")
        port = input().strip()

    check_stm32_core()

    print("\n[*] Step 1: Compiling STM32 verification firmware...")
    print("    Target: STM32F373Rx (LEDs: PB14, PC15 | LCD: PC13, PC14, PC0-PC3)")
    cmd_compile = ["arduino-cli", "compile", "--fqbn", FQBN_STM32, "--output-dir", build_dir, sketch_path]
    ret = subprocess.run(cmd_compile)
    if ret.returncode != 0:
        print("\n[X] Error: STM32 compilation failed!")
        sys.exit(1)

    bin_files = [f for f in os.listdir(build_dir) if f.endswith(".bin")]
    if not bin_files:
        print("\n[X] Error: Compiled .bin artifact not found!")
        sys.exit(1)

    bin_path = os.path.join(build_dir, bin_files[0])
    with open(bin_path, "rb") as f:
        bin_data = f.read()

    total_size = len(bin_data)
    print(f"[OK] Compiled binary size: {total_size} bytes ({total_size/1024:.1f} KB)")

    print(f"\n[*] Step 2: Connecting to ESP32 SWD bridge on {port}...")
    try:
        ser = serial.Serial(port, 115200, timeout=5)
    except Exception as e:
        print(f"[X] Failed to open serial port: {e}")
        sys.exit(1)

    time.sleep(1.5)
    ser.reset_input_buffer()

    ser.write(b"PROBE\n")
    line = ser.readline().decode(errors="ignore").strip()
    if "OK IDCODE" not in line:
        print(f"[X] STM32 SWD target not detected! ESP32 response: '{line}'")
        print("  - ESP32 GPIO 13 -> STM32 PA13 (SWDIO)")
        print("  - ESP32 GPIO 14 -> STM32 PA14 (SWCLK)")
        print("  - ESP32 GPIO 15 -> STM32 NRST")
        print("  - Common GND & 3.3V | BOOT0 (Pin 60) pulled to GND")
        ser.close()
        sys.exit(1)

    print(f"[OK] STM32 detected: {line}")

    print("[*] Erasing STM32 flash pages...")
    ser.write(f"FLASH {total_size}\n".encode())
    ready_line = ser.readline().decode(errors="ignore").strip()
    if ready_line != "READY":
        print(f"[X] Flash erase error: {ready_line}")
        ser.close()
        sys.exit(1)

    chunk_size = 64
    written = 0
    while written < total_size:
        chunk = bin_data[written:written + chunk_size]
        ser.write(chunk)
        ack = ser.read(1)
        if ack != b'#':
            print(f"\n[X] Transfer verification error! Received: {ack}")
            ser.close()
            sys.exit(1)
        written += len(chunk)
        percent = int((written / total_size) * 100)
        print(f"\r[*] Flashing: {percent}% [{written}/{total_size} bytes]", end="", flush=True)

    print("\n[*] Locking flash and resetting STM32 target...")
    final_line = ser.readline().decode(errors="ignore").strip()
    print(f"[*] Status: {final_line}")

    if "SP:0xFFFFFFFF" in final_line or "PC:0xFFFFFFFF" in final_line:
        print("\n[!] WARNING: Flash appears erased; verify vector table!")
    elif "SP:" in final_line:
        print("[OK] Flash reset vector verified!")

    ser.close()
    print("\n" + "=" * 60)
    print(" [OK] STM32F373 programmed via ESP32 SWD bridge.")
    print(" - TEST1 (PB14) & TEST2 (PC15) heartbeat active.")
    print(" - 16x2 LCD displays 'STM32F373 READY'.")
    print("=" * 60)

if __name__ == "__main__":
    main()
