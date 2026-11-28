<div align="center">

# STM32 4-Layer Development Board & Custom ESP32 SWD Flasher

**Altium Designer 4-Layer PCB Project (`SIG-GND-PWR-SIG`): STM32F373RxT / Cortex-M Architecture, Buffered I/O (`74HCT245`), RS-485 (`MAX485`), Op-Amp AFE (`LMV358`), 16×2 LCD & Custom ESP32 SWD Bring-Up Tool**

<br/>

<table>
  <tr>
    <td align="center"><img src="docs/images/stm32_eval_cover.png" alt="Fabricated 4-Layer STM32 PCB" width="420" /></td>
    <td align="center"><img src="docs/images/stm32_eval_board_3d.jpg" alt="Altium Designer 3D PCB View" width="420" /></td>
  </tr>
  <tr>
    <td align="center"><em>Fabricated 4-Layer PCB Hardware (Reflowed &amp; Bench-Tested)</em></td>
    <td align="center"><em>Altium Designer 3D Model (Top Assembly &amp; Routing Clearance)</em></td>
  </tr>
</table>

<br/>

[![Hardware: 4-Layer Altium PCB](https://img.shields.io/badge/Hardware-4--Layer_Altium_PCB-178600?logo=altiumdesigner&logoColor=white)](docs/schematics/STM32_EVAL_BOARD_Schematic.pdf)
[![MCU: STM32 Cortex-M](https://img.shields.io/badge/MCU-STM32F373RxT_%2F_F103-03234B?logo=stmicroelectronics&logoColor=white)](https://www.st.com/)
[![Bring-Up: ESP32 SWD Flasher](https://img.shields.io/badge/Bring--Up-Custom_ESP32_SWD_Flasher-E7352C?logo=espressif&logoColor=white)](tools/esp32-swd-flasher/README.md)
[![Fieldbus: MAX485 RS-485](https://img.shields.io/badge/Fieldbus-RS--485_Modbus_RTU-blue)](firmware/)
[![License: Proprietary Showcase](https://img.shields.io/badge/License-Proprietary_Showcase-red.svg)](LICENSE)

[Schematic (PDF)](docs/schematics/STM32_EVAL_BOARD_Schematic.pdf) • [4-Layer Stackup](#-4-layer-pcb-stackup-altium-designer) • [ESP32 SWD Flasher](tools/esp32-swd-flasher/README.md) • [Firmware](firmware/src/main.cpp) • [Modbus Tool](tools/modbus_tester.py)

</div>

---

## Project Overview

Designed and fabricated as a **final-year Altium Designer 4-layer PCB design & hardware bring-up project**, this board combines digital I/O isolation/buffering, analog signal conditioning, external non-volatile memory, RS-485 communication, and a local operator HMI on a compact 4-layer FR-4 layout.

> **Practical Engineering Note:** When no standalone ST-Link hardware debugger was available on the bench during board bring-up, I wrote a custom bit-banged **ARM Cortex-M SWD programmer on an ESP32** ([`tools/esp32-swd-flasher/`](tools/esp32-swd-flasher/README.md)) to probe the STM32 core (`IDCODE: 0x2BA01477`), erase/program internal flash, and verify on-board status LEDs and the 16×2 HD44780 LCD.

---

## 4-Layer PCB Stackup (Altium Designer)

<p align="center">
  <img src="docs/images/stm32_4layer_stackup.jpg" alt="Altium Designer 4-Layer Stackup: Top Signal, Solid GND Plane, Split PWR Plane, Bottom Signal" width="840" />
  <br/>
  <em>4-Layer Stackup Views from <code>STM32_EVAL_BOARD.PcbDoc</code>: L1 Top Signal, L2 Solid GND Plane, L3 Split PWR Plane (5V/3.3V/VDDA), and L4 Bottom Signal</em>
</p>

---

## Hardware Architecture (Verified from [Schematic PDF](docs/schematics/STM32_EVAL_BOARD_Schematic.pdf))

| Subsystem | Key Components | Engineering Role |
| :--- | :--- | :--- |
| **MCU Core** | `STM32F373RxT` (LQFP64) | ARM Cortex-M4F core with isolated `VDDA` / `VREFSD+` ferrite bead (`L2`) and local decoupling (`10 nF` + `1 µF` + `100 nF`) |
| **Power Rails** | Step-Down Switching Regulator (`U1`) + `LM1117-3.3` (`U2`) | Converts AC/DC field input (`D1` bridge) to `5 VDC` logic/analog bus and clean `3.3 VDC` MCU supply |
| **Buffered Digital I/O** | Dual `74HCT245` Octal Transceivers (`U5`, `U8`) | `8×` Digital Outputs (`P5`) and `8×` Digital Inputs (`P7`) with current-limiting series resistors & 100 nF filtering |
| **Analog Front-End (AFE)** | Quad Dual-Op-Amp `LMV358` (`U9`–`U12`) | `4×` Differential/RC-filtered ADC input channels (`P8`: `uVs1`–`uVs4`) and `3×` buffered DAC output channels (`P9`: `DACOUT1`–`3`) |
| **RS-485 Fieldbus** | `MAX485` (`U7`) + `DE/RE` direction control | Differential `A`/`B` terminal (`P6`) with `120 Ω` termination & protection clamping |
| **Non-Volatile Memory** | `SST25VF080B` (SPI Flash, `U4`) + `M24C64` (I2C EEPROM, `U6`) | External calibration/configuration storage over SPI & I2C |
| **Local HMI** | 16×2 HD44780 LCD (`P2`) + `4×` Tactile Keys | `ENTER`, `ESC`, `UP`, `DOWN` buttons (`S2`–`S5`) + `TEST1`/`TEST2` LEDs (`H4`, `H5`) + SWD 6-pin header (`P4`) |

---

## Hardware Bring-Up: Custom ESP32 SWD Flasher

Located in [`tools/esp32-swd-flasher/`](tools/esp32-swd-flasher/README.md), this utility turns a standard ESP32 into a functional SWD programmer over `GPIO 13` (`SWDIO`), `GPIO 14` (`SWCLK`), and `GPIO 15` (`NRST`):
- Implements the ARM ADIv5 JTAG-to-SWD line reset (`0xE79E`), DP/AP register read-writes (`DHCSR`, `AIRCR`), and STM32F3 2 KB page erase/half-word flash programming.
- Verified on the physical PCB by flashing [`stm32_board_test.ino`](tools/esp32-swd-flasher/examples/stm32_board_test.ino), confirming `IDCODE: 0x2BA01477`, alternating `TEST1` (`PB14`) / `TEST2` (`PC15`) heartbeat LEDs, and driving the 16×2 LCD.

---

## Repository Structure

```
stm32-industrial-eval-board/
├── docs/
│   ├── schematics/
│   │   └── STM32_EVAL_BOARD_Schematic.pdf   # Full 4-sheet Altium schematic & layout PDF
│   └── images/
│       ├── stm32_eval_cover.png             # Fabricated 4-layer PCB photo
│       ├── stm32_eval_board_3d.jpg          # Altium 3D render
│       └── stm32_4layer_stackup.jpg         # 4-layer copper/plane composite (L1–L4)
│
├── firmware/                                # PlatformIO reference Modbus RTU & ADC firmware
│   ├── include/board_pinout.h
│   ├── src/main.cpp
│   └── platformio.ini
│
├── tools/
│   ├── esp32-swd-flasher/                   # Custom ESP32 bit-banged SWD programmer & bring-up test
│   │   ├── esp32_wifi_swd_flasher.ino
│   │   ├── SWD_STM32.h / SWD_STM32.cpp
│   │   ├── 1_flash_esp32.py / 2_flash_stm32.py
│   │   └── examples/stm32_board_test.ino
│   └── modbus_tester.py                     # Python RS-485 diagnostic CLI
│
├── .github/workflows/stm32-build.yml
├── LICENSE
└── README.md
```

---

## Quick Start

### 1. Hardware Bring-Up via ESP32 SWD Flasher
```bash
cd tools/esp32-swd-flasher
python 1_flash_esp32.py COM12
python 2_flash_stm32.py COM12
```

### 2. Build PlatformIO Reference Firmware
```bash
cd firmware
pio run
```

---

## Attribution

Designed & brought up by **[Kadir Mercan](https://www.linkedin.com/in/kadir-mercan-/)**  
*Mechatronics Engineer | Embedded Systems, Multi-Layer PCB Design & Industrial IoT* • [kadirmercan5@gmail.com](mailto:kadirmercan5@gmail.com)
