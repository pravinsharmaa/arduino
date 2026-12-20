# Workspace Hardware Inventory

Consolidated inventory of development boards, shields, displays, and lab hardware used across projects in this workspace. For product-specific BOMs, pinouts, and wiring, see each product's `hardware/` directory.

> **Policy:** Only record verified physical hardware. Mark all unconfirmed specs, part numbers, revisions, and display controllers as `TBD`.

## 1. Microcontroller Boards

| Asset ID | Category | Description | MCU | Logic Voltage | Flash / SRAM | Assigned Project | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `MCU-001` | Dev Board | Arduino UNO R3-compatible board | ATmega328P | 5 V | 32 KB / 2 KB (1 KB EEPROM) | `smart-shooting-training-system` | Verified on `COM5` (`VID_2341&PID_0043`, sig `1E 95 0F`, Optiboot HW 3 / FW 4.4) |

## 2. Shields & Displays

| Asset ID | Category | Description | Controller / IC | Interface | Resolution | Onboard Features | Assigned Project | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `SHD-001` | Shield | Red TFT LCD shield (`tftlcd for arduino uno (spiflash)`) | ILI9341-compatible (`0x9341` fallback; `readID()` returns `0xD3D3`) | 8-bit parallel (`LCD_D0`–`D7`, `RD`/`WR`/`RS`/`CS`/`RST`) | 320×240 (landscape verified by user) | Two `SM245TS` ICs; SD card slot (`SD_SS`/`DI`/`DO`/`SCK`); resistive touch panel (pins/cal: pending `touch-controller-test`) | `smart-shooting-training-system` | Display verified; touch calibration pending |

## 3. Storage Media & Peripherals

| Asset ID | Category | Description | Specs | Assigned Project | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `STO-001` | microSD / SD Card | Card for TFT shield SD slot | Capacity / class / filesystem TBD | `smart-shooting-training-system` | TBD (confirm presence & slot form factor) |

## 4. Planned / Future Hardware

- ESP32 development boards — TBD (future products or product evolution)
- STM32 development boards — TBD (future products)
- Additional sensors, enclosures, power supplies — TBD per product specification

## 5. Notes

- Assign stable Asset IDs (`MCU-xxx`, `SHD-xxx`, `STO-xxx`, `PWR-xxx`, `SNS-xxx`) as hardware enters the lab.
- Cross-reference product-level details for the Smart Shooting Training System in [`projects/smart-shooting-training-system/hardware/components.md`](../projects/smart-shooting-training-system/hardware/components.md).
