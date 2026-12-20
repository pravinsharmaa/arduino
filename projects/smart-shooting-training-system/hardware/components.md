# Prototype Hardware Components

Hardware inventory and technical specification tracker for the **Smart Shooting Training System** prototype.

> **Engineering Policy:** Do not assume or fabricate specifications. Every unconfirmed attribute is explicitly marked `TBD` until physically inspected or datasheet-verified.

## 1. Known Hardware Inventory

| Asset ID | Role | Component | Key Known Specs | Status |
| :--- | :--- | :--- | :--- | :--- |
| `MCU-001` | Main Controller | Arduino UNO R3-compatible board | ATmega328P, 5 V logic, 32 KB Flash, 2 KB SRAM, 1 KB EEPROM, 16 MHz clock (standard UNO R3 — confirm crystal/resonator on board) | Available |
| `SHD-001` | Display / Storage Shield | Arduino-compatible TFT LCD shield | Form factor compatible with Arduino UNO headers; includes onboard SD card slot | Pending identification |

## 2. Known vs. Unknown Specifications

### 2.1 Microcontroller Board (`MCU-001`)

| Specification | Value | Verification Status |
| :--- | :--- | :--- |
| Architecture | 8-bit AVR | Known |
| MCU Part Number | ATmega328P | Known (verify package: DIP-28 vs. TQFP-32) |
| Operating / Logic Voltage | 5 V | Known |
| Flash Memory | 32 KB (approx. 31.5 KB usable with Optiboot) | Known |
| SRAM | 2 KB | Known |
| EEPROM | 1 KB | Known |
| Host Serial Port / FQBN | `COM5` (`arduino:avr:uno`) | Confirmed via `arduino-cli board list` |
| USB VID / PID / Serial | `VID_2341` / `PID_0043` / `14011` | Confirmed via Windows PnP (`Arduino Uno`) |
| Board Manufacturer / Clone Revision | TBD | Unverified (visually inspect PCB silkscreen) |
| USB-to-Serial Bridge IC | TBD (VID/PID matches ATmega16U2 Uno R3 descriptor) | Visually confirm IC markings |
| Clock Source & Frequency | TBD (expected 16 MHz) | Unverified |
| 3.3 V Regulator Max Current | TBD | Unverified |
| External Power Input Supply (barrel jack / VIN) | TBD | Unverified |

### 2.1.1 Development Workstation Toolchain (Observed)

| Item | Observed Value | Notes |
| :--- | :--- | :--- |
| `arduino-cli` | `1.6.0` (bundled with Arduino IDE) | At `C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe` |
| Core Package | `arduino:avr` `1.8.8` | Up to date |
| Built-in Libraries (`Arduino15`) | `Arduino_BuiltIn`, `Ethernet`, `Firmata`, `Keyboard`, `LiquidCrystal`, `Mouse`, `SD`, `Servo`, `Stepper`, `TFT` | Built-in `TFT` library is **only** for the legacy ST7735 Arduino TFT screen — do **not** assume compatibility with `SHD-001` |
| Third-Party TFT Libraries | None installed | Intentionally deferred until `SHD-001` is identified |

### 2.2 TFT LCD Shield (`SHD-001`)

| Specification | Value | Verification Status |
| :--- | :--- | :--- |
| Display Type | TFT LCD | Known |
| Shield Form Factor | Arduino UNO-compatible plug-in shield (red PCB) | Verified |
| PCB Silkscreen / Model Markings | `"tftlcd for arduino uno (spiflash)"` | Reported by user |
| Onboard Buffer / Level-Shifter ICs | Two `SM245TS` octal bus transceiver ICs | Reported by user (confirm VCC rail / 5 V tolerance datasheet for production) |
| Onboard SD Card Slot | Present (`SD_SS`, `SD_DI`, `SD_DO`, `SD_SCK`) | Reported by user (card presence & form factor: TBD) |
| Display Controller IC | ILI9341-compatible (`0x9341` driver fallback) | User-verified rendering with `0x9341`; `readID()` returned `0xD3D3` on `COM5` |
| Interface Type | 8-bit parallel (`LCD_D0`–`LCD_D7`, `LCD_CS`, `LCD_RS`, `LCD_WR`, `LCD_RD`, `LCD_RST`) | Verified |
| Screen Diagonal Size (inches) | TBD | Unverified |
| Native Resolution (px × px) | `320 × 240` (landscape `setRotation(1)` confirmed) | Verified |
| Color Depth | 16-bit RGB565 (via `MCUFRIEND_kbv`) | Verified |
| Backlight Control (hardwired vs. PWM pin) | TBD (always on when powered) | Unverified |
| Touch Panel Presence & Type | 4-wire resistive overlay (assumed on `SHD-001` — verify via `touch-controller-test.ino`) | Pending hardware run |
| Touch Pin Wiring (`XP`, `XM`, `YP`, `YM`) | **TBD** (auto-detected at runtime by `touch-controller-test.ino`) | Pending hardware run |
| Touch Calibration (`LEFT`/`RIGHT`/`TOP`/`BOTTOM`, `SWAP_XY`) | **TBD** | Pending hardware run |
| Peak Current Draw (backlight + SD active) | TBD | Unverified |

### 2.3 Storage & Accessories

| Specification | Value | Verification Status |
| :--- | :--- | :--- |
| SD / microSD Card Presence | TBD | Unverified |
| Card Capacity & Filesystem (FAT16 / FAT32) | TBD | Unverified |
| USB Programming Cable | TBD | Unverified |
| Target Production MCU (if migrating beyond ATmega328P) | TBD | Future decision |

## 3. Physical Inspection Checklist (Phase 0 Gate)

No PCB photographs or markings for `SHD-001` are currently stored in `hardware/wiring-diagrams/`. Do **not** drive TFT GPIO pins or install controller libraries until these items are completed:

1. [ ] Save clear, sharp photos under `hardware/wiring-diagrams/`:
   - Top of `SHD-001` (screen side, including flex ribbon area if visible and slot markings).
   - Bottom of `SHD-001` (full PCB, every silkscreen pin label, ICs, resistor packs, SD socket).
   - Top of `MCU-001` (confirm DIP-28 vs. TQFP-32 ATmega328P, USB-serial chip, board markings).
   - Side view showing shield seated on `MCU-001` (confirm header alignment, no overhanging/shorted pins, ICSP header connection if any).
2. [ ] Record exact PCB silkscreen text and revision (e.g., `mcufriend.com`, `2.4" TFT LCD Shield`, `3.5" TFT LCD Shield`, controller markings if printed, flex cable codes).
3. [ ] Record markings on all active ICs on the bottom of `SHD-001` (e.g., `74HC245`, `74LVC245`, `LVC245A`, `XPT2046`, voltage regulator markings, transistor/MOSFET for backlight).
4. [ ] Confirm SD socket form factor (full-size SD vs. microSD) and trace its `CS`, `MOSI`, `MISO`, `SCK` lines.
5. [ ] Verify 5 V → 3.3 V level shifting on both LCD lines and SD lines (note: `74HC245` powered at 3.3 V is common on inexpensive UNO shields and may differ from true 5 V-tolerant `74LVC245`).
6. [ ] Confirm whether `SHD-001` leaves `D0`/`D1` (UART) and `A4`/`A5` (I2C) unconnected or uses them.
7. [ ] Update Sections 2.1–2.3 and `pin-mapping.md`, then confirm the bus mode before unlocking `tft-controller-test.ino`.

## 4. Candidate Shield Topologies & Library Compatibility (REFERENCE ONLY — NOT VERIFIED)

| Topology | Typical Visual Clues on PCB | Typical Controller Family | Candidate Library (Post-ID Only) | Notes / Risks |
| :--- | :--- | :--- | :--- | :--- |
| **8-bit Parallel UNO Shield** (e.g., Mcufriend-style 2.4"/2.8"/3.5") | Pin labels `LCD_D0..D7`, `LCD_RD/WR/RS/CS/RST` on `A0–A4` and `D2–D9`; `SD_CS/DI/DO/SCK` on `D10–D13`; two 20-pin buffer ICs (often `74HC245`) | ILI9341, ILI9325, ILI9486, ILI9488, ST7789, RM68140, etc. (cannot know without test) | `MCUFRIEND_kbv` + `Adafruit_GFX` | Heavy pin usage; `A4` often used for `LCD_RST` (blocks I2C); SD uses `D10–D13` (conflicts with any other SPI device on `D10–D13`) |
| **SPI TFT UNO Shield** | Pin labels `SCK`, `MOSI`, `MISO`, `CS`, `DC`/`RS`, `RST`, `BL` (plus `SD_CS`); ICSP 6-pin header populated or `D11–D13` used | ST7735, ILI9341, ST7789, ILI9488 | `Adafruit_ILI9341` / `Adafruit_ST7735` / `Adafruit_ST7789` + `Adafruit_GFX` | Shared SPI bus with SD card — `SD_CS` and `LCD_CS` must never be asserted simultaneously |

> **Note:** Controller identification is **NOT** confirmed until a successful read-only hardware test on the verified bus returns the controller ID and matches observed rendering behavior.
