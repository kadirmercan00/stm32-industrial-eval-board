# ESP32-Based STM32 SWD Flasher

Custom bit-banged **Serial Wire Debug (SWD)** programmer running on an **ESP32** to probe, erase, flash, and reset the **STM32F373Rx** target board without requiring a dedicated ST-Link hardware debugger.

---

## Hardware Wiring (ESP32 -> STM32F373Rx LQFP64)

| Signal | ESP32 GPIO | STM32 Pin (LQFP64) | Notes |
| :--- | :--- | :--- | :--- |
| **GND** | `GND` | `VSS / GND` | Common ground reference |
| **SWDIO** | `GPIO 13` | `PA13` (Pin 46) | Bidirectional SWD data |
| **SWCLK** | `GPIO 14` | `PA14` (Pin 49) | SWD clock line |
| **NRST** | `GPIO 15` | `NRST` (Pin 7) | Hardware target reset |
| **BOOT0** | — | `BOOT0` (Pin 60) | Pulled to `GND` (Flash boot) |
| **Power** | `3.3V` | `VDD / VDDA` | Shared 3.3V logic rail |

---

## Bring-Up Workflow

### 1. Flash the ESP32 SWD Bridge
```bash
python 1_flash_esp32.py COM12
```

### 2. Compile & Flash the STM32 Verification Firmware
```bash
python 2_flash_stm32.py COM12
```

The script verifies `STMicroelectronics:stm32` support via `arduino-cli`, compiles `examples/stm32_board_test.ino`, probes the Cortex-M core (`IDCODE: 0x2BA01477`), unlocks and erases STM32F3 2 KB flash pages, transfers 64-byte chunks with `#` ACKs, and verifies the reset vector before releasing the target:
- `TEST1` (`PB14`) and `TEST2` (`PC15`) LEDs alternate as a hardware heartbeat.
- The 16x2 HD44780 LCD displays **`STM32F373 READY`**.
