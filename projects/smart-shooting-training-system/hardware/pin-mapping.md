# Pin Mapping

Pin allocation record for the **Smart Shooting Training System** prototype (`MCU-001` + `SHD-001`).

> **Important:** Do **not** drive arbitrary GPIO pins or assume common shield pinouts until the physical PCB silkscreen of `SHD-001` is inspected and verified. All shield assignments are currently `TBD`.

## 1. Arduino UNO R3-Compatible (`MCU-001`) + Red TFT Shield (`SHD-001`) Allocation

Mapping matches `MCUFRIEND_kbv` `3.0.0-Release` (`utility/mcufriend_shield.h`) for `ATmega328P`, verified for display rendering with `0x9341` fallback. Touch pins are **NOT** assumed yet—run `firmware/touch-controller-test/touch-controller-test.ino` to detect exact `(XP, XM, YP, YM)` continuity pairs.

| UNO Pin | ATmega328P Port | Display / Shield Signal | Shared Touch Role | Notes / Verification Status |
| :--- | :--- | :--- | :--- | :--- |
| `D0` (RX) | `PD0` | USB-Serial RX (`115200` baud) | — | Reserved for debug/telemetry |
| `D1` (TX) | `PD1` | USB-Serial TX (`115200` baud) | — | Reserved for debug/telemetry |
| `D2` | `PD2` | `LCD_D2` | TBD (unlikely) | Verified display bus |
| `D3` | `PD3` | `LCD_D3` | TBD (unlikely) | Verified display bus |
| `D4` | `PD4` | `LCD_D4` | TBD (unlikely) | Verified display bus |
| `D5` | `PD5` | `LCD_D5` | TBD (scanned) | Verified display bus |
| `D6` | `PD6` | `LCD_D6` | TBD (scanned) | Common mcufriend touch candidate |
| `D7` | `PD7` | `LCD_D7` | TBD (scanned) | Common mcufriend touch candidate |
| `D8` | `PB0` | `LCD_D0` | TBD (scanned) | Common mcufriend touch candidate |
| `D9` | `PB1` | `LCD_D1` | TBD (scanned) | Common mcufriend touch candidate |
| `D10` | `PB2` | `SD_SS` (SPI CS) | — | Held `HIGH` (deselected) in firmware |
| `D11` | `PB3` | `SD_DI` (SPI MOSI) | — | SD interface (unused so far) |
| `D12` | `PB4` | `SD_DO` (SPI MISO) | — | SD interface (unused so far) |
| `D13` | `PB5` | `SD_SCK` (SPI SCK) | — | SD interface (unused so far) |
| `A0` (`D14`) | `PC0` | `LCD_RD` | TBD (scanned) | `readID()` returned `0xD3D3` (read-blocked/write-only bus) |
| `A1` (`D15`) | `PC1` | `LCD_WR` | TBD (scanned) | Common mcufriend touch candidate (`YP` or `XM`) |
| `A2` (`D16`) | `PC2` | `LCD_RS` (CD) | TBD (scanned) | Common mcufriend touch candidate (`XM` or `YP`) |
| `A3` (`D17`) | `PC3` | `LCD_CS` | TBD (scanned) | Common mcufriend touch candidate |
| `A4` (`D18`) | `PC4` | `LCD_RST` | TBD (scanned) | **Conflicts with hardware I2C `SDA`** |
| `A5` (`D19`) | `PC5` | Unused by `MCUFRIEND_kbv` | — | Confirm free on PCB; I2C unusable alone while `A4` is `LCD_RST` |

### 1.1 Confirmed Touch Pin Wiring & Calibration (Fill After Running `touch-controller-test.ino`)

| Parameter | Value | Status |
| :--- | :--- | :--- |
| `TOUCH_PIN_XP` | TBD | Pending `touch-controller-test.ino` |
| `TOUCH_PIN_XM` | TBD | Pending `touch-controller-test.ino` |
| `TOUCH_PIN_YP` | TBD | Pending `touch-controller-test.ino` |
| `TOUCH_PIN_YM` | TBD | Pending `touch-controller-test.ino` |
| `TOUCH_SWAP_XY` (for `ROTATION = 1`) | TBD | Pending `touch-controller-test.ino` |
| `TOUCH_TS_LEFT` / `TOUCH_TS_RIGHT` | TBD / TBD | Pending `touch-controller-test.ino` |
| `TOUCH_TS_TOP` / `TOUCH_TS_BOTTOM` | TBD / TBD | Pending `touch-controller-test.ino` |

> **Important:** After every `ts.getPoint()` call, shared analog pins (`YP` and `XM`) **must** be restored to `pinMode(..., OUTPUT); digitalWrite(..., HIGH);` before issuing TFT draw calls.

## 2. Power Rails

| Header Pin | Function | Connected To | Status |
| :--- | :--- | :--- | :--- |
| `5V` | Regulated 5 V rail | `SHD-001` (verify regulator/level shifter) | TBD |
| `3.3V` | Regulated 3.3 V rail | `SHD-001` (verify current draw vs. UNO limit) | TBD |
| `GND` | Ground | Common ground | Known |
| `VIN` | Unregulated input | Unused on USB power | Known |

## 3. LCD vs. SD Interface Conflict Matrix (To Verify on `SHD-001`)

| Interface / Pin Group | Potential Conflict Risk | Verification Required | Status |
| :--- | :--- | :--- | :--- |
| `D10` (`SS`) | Shared between `SD_CS`, `LCD_CS`, or SPI chip-select | Confirm exact pin label for `SD_CS` and `LCD_CS` | TBD |
| `D11`–`D13` (`MOSI`, `MISO`, `SCK`) | Shared SPI bus if both LCD and SD use SPI; also conflict with `LCD_D3`–`LCD_D5` if a shield routes parallel data across `D11`–`D13` (unusual but verify!) | Trace PCB or read silkscreen on `D10`–`D13` and ICSP 2×3 header | TBD |
| `D2`–`D9` | Typical 8-bit parallel LCD data bus (`D2–D7` + `D8–D9`) leaves no room for extra parallel peripherals | Verify exact `LCD_D0..D7` labels | TBD |
| `A0`–`A4` | Typical parallel LCD control pins (`RD`, `WR`, `RS`, `CS`, `RST`); `A4` blocks hardware I2C (`SDA`) | Verify `A0`–`A5` labels and confirm touch pins (`YP`, `XM`, `YM`, `XP`) if resistive touch exists | TBD |
| `D0`–`D1` (`RX`, `TX`) | UART conflict breaks USB Serial debug/upload | Confirm `SHD-001` leaves `D0`–`D1` unconnected | TBD |
| `3.3V` / `5V` Logic Levels | Driving 3.3 V SD card or TFT controller directly from 5 V UNO I/O risks damage or erratic reads | Verify level-shifter ICs and power rail routing | TBD |

## 4. Bus & Conflict Check Checklist (To Complete After Inspection)

- [ ] Confirm whether TFT uses 8-bit parallel or SPI interface.
- [ ] Confirm exact `SD_CS` pin and SPI bus lines (`D11`–`D13` vs. ICSP header).
- [ ] Confirm whether `LCD` and `SD` share any pins or bus lines (and verify idle CS pull-ups / deassertion).
- [ ] Confirm whether `A4`/`A5` (I2C) are blocked by the shield.
- [ ] Confirm whether touch pins (if present) share digital/analog pins with TFT control lines (common on resistive shields: `XM`/`YP` shared with `LCD_RS`/`LCD_CS`/`D8`/`D9`).
- [ ] Confirm `D0`/`D1` (Serial) are completely unpopulated/unloaded by `SHD-001`.
- [ ] List all verified free pins available for future non-safety-critical inputs/communication.
