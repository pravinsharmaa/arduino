# Hardware Pin Configuration & Wiring Reference

Complete pin configuration for the **Smart Shooting Training System — UNO Display Controller** (`uno-display-controller`, `v0.1.0-demo`).

> **Source of Truth:** Every pin assignment, constant, and library version below was extracted directly from the inspected firmware source files and installed library headers—**not** from assumptions. Items not confirmed on physical hardware are explicitly marked **`NEEDS VERIFICATION`**.
>
> **Safety Scope:** Benchtop display + touch + NRF24L01 demo transmitter prototype only. No receiver, relay, firearm control, shooting authorization, or safety-critical lighting hardware is connected or supported.

---

## 1. Status Legend

| Label | Meaning |
| :--- | :--- |
| **`VERIFIED`** | Confirmed by live hardware test on `COM5` (`ATmega328P`, signature `1E 95 0F`) or directly in compiled library/core header. |
| **`CONDITIONAL`** | Configured in `uno-display-controller` source code, but valid on hardware **only** if stated constraints are met (e.g., SD slot empty). |
| **`NEEDS VERIFICATION`** | Not yet confirmed on physical hardware or still using placeholder values in source code. |

---

## 2. Complete Arduino UNO Connection Table

Cross-checked against:
- `firmware/uno-display-controller/app_config.h`
- `firmware/uno-display-controller/display_ui.cpp`
- `firmware/uno-display-controller/touch_input.cpp`
- `firmware/uno-display-controller/rf_tx.cpp`
- `libraries/MCUFRIEND_kbv/utility/mcufriend_shield.h` (`__AVR_ATmega328P__` block)
- `arduino:avr` `1.8.8` `variants/standard/pins_arduino.h`

| UNO Pin | AVR Port | TFT Shield (`SHD-001`) | SD Slot (`SHD-001`) | Touch (Resistive) | NRF24L01 (TX) | Status & Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `D0` (RX) | `PD0` | Unused | — | — | — | **`VERIFIED`** — USB-Serial RX (`115200` baud) |
| `D1` (TX) | `PD1` | Unused | — | — | — | **`VERIFIED`** — USB-Serial TX (`115200` baud) |
| `D2` | `PD2` | `LCD_D2` | — | Scanned (`2..9`) | — | **`VERIFIED`** — 8-bit parallel data bus |
| `D3` | `PD3` | `LCD_D3` | — | Scanned (`2..9`) | — | **`VERIFIED`** — 8-bit parallel data bus |
| `D4` | `PD4` | `LCD_D4` | — | Scanned (`2..9`) | — | **`VERIFIED`** — 8-bit parallel data bus |
| `D5` | `PD5` | `LCD_D5` | — | Scanned (`2..9`) | — | **`VERIFIED`** — 8-bit parallel data bus |
| `D6` | `PD6` | `LCD_D6` | — | Scanned (`2..9`) | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `D7` | `PD7` | `LCD_D7` | — | Scanned (`2..9`) | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `D8` | `PB0` | `LCD_D0` | — | Fallback `TOUCH_PIN_XP` | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `D9` | `PB1` | `LCD_D1` | — | Fallback `TOUCH_PIN_YM` | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `D10` (`SS`) | `PB2` | — | `SD_SS` | — | **`CSN`** (`NRF_CSN_PIN`) | **`CONDITIONAL`** — SD slot **MUST remain EMPTY**; held `HIGH` in `beginTft()` and `RfTx::begin()` |
| `D11` (`MOSI`) | `PB3` | — | `SD_DI` | — | **`MOSI`** | **`CONDITIONAL`** — Hardware SPI (`PIN_SPI_MOSI = 11`); same net as **ICSP pin 4**; SD slot **MUST be EMPTY** |
| `D12` (`MISO`) | `PB4` | — | `SD_DO` | — | **`MISO`** | **`CONDITIONAL`** — Hardware SPI (`PIN_SPI_MISO = 12`); same net as **ICSP pin 1**; verify `SD_DO` tri-states when empty (`NEEDS VERIFICATION`) |
| `D13` (`SCK`) | `PB5` | — | `SD_SCK` | — | **`SCK`** | **`CONDITIONAL`** — Hardware SPI (`PIN_SPI_SCK = 13`); same net as **ICSP pin 3**; shared with UNO onboard LED |
| `A0` (`D14`) | `PC0` | `LCD_RD` | — | Scanned (`A0..A4`) | — | **`VERIFIED`** (pin def) / `readID()` returned `0xD3D3` (write-only/read-blocked bus) |
| `A1` (`D15`) | `PC1` | `LCD_WR` | — | Scanned (`A0..A4`) | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `A2` (`D16`) | `PC2` | `LCD_RS` (CD) | — | Fallback `TOUCH_PIN_XM` | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `A3` (`D17`) | `PC3` | `LCD_CS` | — | Fallback `TOUCH_PIN_YP` | — | **`VERIFIED`** (LCD) / Touch: **`NEEDS VERIFICATION`** |
| `A4` (`D18`) | `PC4` | `LCD_RST` | — | Scanned (`A0..A4`) | — | **`VERIFIED`** (LCD) — **blocks hardware I2C `SDA`** |
| `A5` (`D19`) | `PC5` | Unused | — | — | **`CE`** (`NRF_CE_PIN`) | **`CONDITIONAL`** — Only completely free UNO header pin when `SHD-001` is seated |

### 2.1 Arduino UNO 2×3 ICSP Header Reference (Alternative Tap for NRF24L01 SPI)

On Arduino UNO R3 (`ATmega328P`), the ICSP header is electrically identical to `D11`–`D13`:

| ICSP Pin | Signal | Equivalent UNO Pin | NRF24L01 Pin | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `1` | `MISO` | `D12` | `MISO` (pin 7) | Marked by small dot/arrow on PCB |
| `2` | `5V` | `5V` | **DO NOT CONNECT to NRF `VCC`!** | May power a **regulated 3.3 V adapter module** if current suffices |
| `3` | `SCK` | `D13` | `SCK` (pin 5) | Hardware SPI clock |
| `4` | `MOSI` | `D11` | `MOSI` (pin 6) | Hardware SPI MOSI |
| `5` | `RESET` | `RESET` | Unconnected | Do not connect |
| `6` | `GND` | `GND` | `GND` (pin 1) | Common ground |

---

## 3. TFT LCD Pin Assignments (Extracted from `MCUFRIEND_kbv`)

From `libraries/MCUFRIEND_kbv/utility/mcufriend_shield.h` lines 25–40 (`__AVR_ATmega328P__`):

| Shield Pin | UNO Pin | AVR Register / Bit | Configuration in `app_config.h` | Status |
| :--- | :--- | :--- | :--- | :--- |
| `LCD_D0` | `D8` | `PB0` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** (renders 320×240) |
| `LCD_D1` | `D9` | `PB1` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D2` | `D2` | `PD2` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D3` | `D3` | `PD3` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D4` | `D4` | `PD4` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D5` | `D5` | `PD5` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D6` | `D6` | `PD6` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_D7` | `D7` | `PD7` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_RD` | `A0` | `PC0` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** pin / readback returns `0xD3D3` |
| `LCD_WR` | `A1` | `PC1` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_RS` (CD) | `A2` | `PC2` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_CS` | `A3` | `PC3` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| `LCD_RST` | `A4` | `PC4` | Implicit via `MCUFRIEND_kbv` | **`VERIFIED`** |
| Backlight | — | — | Not controllable in software | **`NEEDS VERIFICATION`** (hardwired on/fixed) |

**Display settings in `app_config.h`:**
- `DISPLAY_ROTATION = 1U` (landscape `320 × 240`)
- `DISPLAY_WIDTH = 320`, `DISPLAY_HEIGHT = 240`
- `DISPLAY_WRITE_ONLY_ID = 0xD3D3U` (raw `readID()` result observed on `COM5`)
- `DISPLAY_FALLBACK_ID = 0x9341U` (confirmed working ILI9341-compatible driver)

---

## 4. Touchscreen Pin Assignments & Calibration Values

Extracted directly from `app_config.h` lines 45–64 and `touch_input.cpp`:

> **CRITICAL HONESTY NOTE:** When `touch-controller-test.ino` and `uno-display-controller.ino` were run on `COM5`, the auto-detection scan across `A0`–`A4` × `D2`–`D9` (`0 < ADC < 120`) returned **`0` resistive pin pairs** (`[TOUCH] Not detected`). **Do not treat the fallback values below as verified hardware calibration.**

| Macro in `app_config.h` | Current Value in Code | Status |
| :--- | :--- | :--- |
| `TOUCH_AUTO_DETECT_PINS` | `1` (scans `A0..A4` × `D2..D9` at boot) | Active |
| `TOUCH_CALIBRATION_VERIFIED` | `0` (not calibrated) | **`NEEDS VERIFICATION`** |
| `TOUCH_PIN_XP` | `8` (`D8`) — *fallback only when auto-detect is `0`* | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_PIN_XM` | `A2` — *fallback only when auto-detect is `0`* | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_PIN_YP` | `A3` — *fallback only when auto-detect is `0`* | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_PIN_YM` | `9` (`D9`) — *fallback only when auto-detect is `0`* | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_SWAP_XY` | `1` | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_TS_LEFT` | `150` | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_TS_RIGHT` | `920` | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_TS_TOP` | `150` | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_TS_BOTTOM` | `920` | **`NEEDS VERIFICATION`** (placeholder) |
| `TOUCH_MIN_PRESSURE` | `150` | Active default |
| `TOUCH_MAX_PRESSURE` | `1000` | Active default |
| `TOUCH_RX_OHMS` | `300U` | Active default |
| `TOUCH_DEBOUNCE_MS` | `40UL` | Active default |

**Shared-pin restoration (`touch_input.cpp`):** After every `g_ts.getPoint()` read, `restoreSharedPins()` sets `g_yp` and `g_xm` back to `OUTPUT` / `HIGH` so TFT control lines remain stable.

---

## 5. NRF24L01 Transmitter Pin Assignments & Radio Configuration

Extracted directly from `app_config.h` lines 76–81 and `rf_tx.cpp`:

| NRF24L01 Pin | Signal | Connected To | Status |
| :--- | :--- | :--- | :--- |
| `1` | `GND` | Common `GND` (UNO + 3.3 V regulator) | **`CONDITIONAL`** |
| `2` | `VCC` | **Dedicated regulated `3.3 V` supply ONLY** | **`CONDITIONAL`** — **NEVER 5 V!** |
| `3` | `CE` | UNO `A5` (`NRF_CE_PIN`) | **`CONDITIONAL`** |
| `4` | `CSN` | UNO `D10` (`NRF_CSN_PIN`) | **`CONDITIONAL`** (SD slot must be empty) |
| `5` | `SCK` | UNO `D13` / ICSP pin `3` | **`CONDITIONAL`** (SPI bus shared with shield `SD_SCK`) |
| `6` | `MOSI` | UNO `D11` / ICSP pin `4` | **`CONDITIONAL`** (SPI bus shared with shield `SD_DI`) |
| `7` | `MISO` | UNO `D12` / ICSP pin `1` | **`CONDITIONAL`** (SPI bus shared with shield `SD_DO`) |
| `8` | `IRQ` | Unconnected | Unused in polling TX driver |

**Radio configuration in `rf_tx.cpp`:**
- Mode: **Transmitter only** (`stopListening()`)
- Channel: `108` (`2508 MHz`)
- Data rate: `RF24_250KBPS` (`250 kbps`)
- PA level: `RF24_PA_LOW`
- Auto-ACK: Enabled (`setAutoAck(true)`)
- Retries: `setRetries(5, 15)` (`1500 µs` delay, `15` retries)
- Address (5 bytes): `"SST01"` (`{'S','S','T','0','1'}`)
- Payload size: Fixed `13 bytes` (`DemoTelemetryPacket`, packed, XOR checksum at byte 12)
- Interval: `2000 ms` non-blocking (`millis()`)
- Current benchtop test status (`COM5`): `[RF24] Init FAILED` (expected when NRF24L01 is not yet wired) — **`NEEDS VERIFICATION`** with physical radio attached.

---

## 6. Power & Ground Requirements

| Subsystem | Voltage | Current / Decoupling Notes | Status |
| :--- | :--- | :--- | :--- |
| Arduino UNO R3 (`MCU-001`) | `5 V` via USB (or regulated external supply on `VIN`/barrel jack) | Standard USB port supplies up to 500 mA | **`VERIFIED`** (USB power) |
| TFT LCD Shield (`SHD-001`) | `5 V` & `3.3 V` via UNO headers | Backlight + two `SM245TS` buffers; peak current draw not measured | **`NEEDS VERIFICATION`** |
| NRF24L01(+) module | **`3.3 V` ONLY** (Nordic spec `1.9–3.6 V`) | **NEVER connect `VCC` to `5 V`.** Use a dedicated regulated 3.3 V supply (e.g., AMS1117-3.3 adapter base board) with **`10 µF` electrolytic + `100 nF` ceramic** capacitors right across `VCC` and `GND`. UNO's onboard 3.3 V rail may droop under TFT backlight + TX spikes (especially `PA+LNA` variants). | **`CONDITIONAL`** / **`NEEDS VERIFICATION`** |
| Ground reference | `GND` | Tie UNO `GND`, external 3.3 V supply `GND`, and NRF24L01 `GND` together (common ground). | Mandatory |

---

## 7. Shared Pins & Conflict Analysis

| Conflict Area | Pins Involved | Impact | Mitigation / Status |
| :--- | :--- | :--- | :--- |
| **SD Card vs. NRF24L01 (SPI)** | `D10` (`SS`/`CSN`), `D11` (`MOSI`), `D12` (`MISO`), `D13` (`SCK`) | Both use hardware SPI; `D10` is directly assigned to `NRF_CSN_PIN`. | **Keep SD card slot EMPTY.** Verify shield `SD_DO` (`MISO`) tri-states when empty (`NEEDS VERIFICATION`). |
| **TFT vs. Resistive Touch** | Potential overlap on `D6`–`D9`, `A1`–`A4` | Touch scanning alters LCD pin modes; reading touch drives shared pins temporarily. | Firmware re-calls `DisplayUi::beginTft()` after boot pin scan and runs `restoreSharedPins()` after every `getPoint()`. Actual touch wiring: **`NEEDS VERIFICATION`**. |
| **TFT Reset vs. I2C** | `A4` (`LCD_RST` = `SDA`) | Hardware I2C (`Wire`) cannot be used while `SHD-001` is seated. | Do not attach I2C devices to `A4`/`A5`. |
| **Physical Header Access** | `D10`–`D13`, `A5` | Plugging `SHD-001` directly onto UNO covers header sockets. | Use a stacking/pass-through header shield, screw shield, or tap `MOSI`/`MISO`/`SCK` via ICSP + tap `D10`/`A5`. |
| **TFT Readback** | `A0` (`LCD_RD`) | `readID()` returns `0xD3D3` instead of `0x9341`. | Firmware uses explicit `0x9341` fallback (`DISPLAY_FALLBACK_ID`). |
| **Flash Headroom** | ATmega328P Flash | Compiled `uno-display-controller` uses `30,672 / 32,256 B` (**95%**). | Do not add SD library or extra features on UNO; migrate to **Mega 2560** or **ESP32** if needed. |
| **Onboard LED vs. SCK** | `D13` (`SCK`) | Built-in `L` LED flickers during SPI activity (harmless on UNO R3 buffered LED). | No action needed. |
| **UART vs. Shield** | `D0` (`RX`), `D1` (`TX`) | Required for flashing & `115200` baud Serial Monitor. | **`VERIFIED`** free / operational during uploads & captures. |

---

## 8. Text-Based Wiring Diagram

```text
                    +------------------------------------------+
                    |    USB Cable (5V Power + Serial 115200)  |
                    +---------------------+--------------------+
                                          |
  +---------------------------------------|------------------------------------+
  |                      ARDUINO UNO R3 (ATmega328P)                           |
  |                                                                            |
  |  [D2..D7]  [D8,D9]  [A0..A4]     [A5]   [D10]   [D11/ICSP4] [D12/ICSP1] [D13/ICSP3]
  +-----|---------|--------|-----------|------|----------|-----------|-----------|----+
        |         |        |           |      |          |           |           |
        v         v        v           |      |          |           |           |
  +---------------------------------+  |      |          |           |           |
  |   SHD-001 Red TFT LCD Shield    |  |      |          |           |           |
  |  "tftlcd for arduino uno        |  |      |          |           |           |
  |   (spiflash)"  2x SM245TS       |  |      |          |           |           |
  |                                 |  |      |          |           |           |
  |  LCD_D2..D7 <- D2..D7           |  |      |          |           |           |
  |  LCD_D0..D1 <- D8..D9           |  |      |          |           |           |
  |  RD/WR/RS/CS/RST <- A0..A4      |  |      |          |           |           |
  |  SD Slot: [*** KEEP EMPTY ***]  |  |      |          |           |           |
  |  (SD_SS=D10, DI=D11, DO=D12,    |  |      |          |           |           |
  |   SCK=D13 -> DO NOT INSERT SD)  |  |      |          |           |           |
  +---------------------------------+  |      |          |           |           |
                                       |      |          |           |           |
                                      CE     CSN       MOSI        MISO         SCK
                                       |      |          |           |           |
                                       v      v          v           v           v
                                 +-------------------------------------------------+
                                 |               NRF24L01(+) Module                |
                                 |             (Transmitter ONLY)                  |
                                 |  CE(3)  CSN(4)  MOSI(6)  MISO(7)  SCK(5)  IRQ(8)|
                                 |  VCC(2)    GND(1)                         (NC)  |
                                 +----+--------+-----------------------------------+
                                      |        |
            +-------------------------+        +-------------------+
            |                                                      |
            v                                                      v
  +-----------------------------+                        +------------------+
  | Dedicated Regulated 3.3V    |                        |   Common GND     |
  | Supply (e.g., AMS1117-3.3   +------------------------|  (tie to UNO GND)|
  | NRF24 adapter board)        |       GND              +------------------+
  | + 10 uF & 100 nF across     |
  |   VCC & GND near radio      |
  | *** NEVER CONNECT TO 5V *** |
  +-----------------------------+
```

---

## 9. Libraries, Tooling & Compiled Sketch Verification

Confirmed against the final compiled build of `firmware/uno-display-controller/` for **`arduino:avr:uno`**:

| Component | Exact Version | Source / Role |
| :--- | :--- | :--- |
| `arduino-cli` | `1.6.0` | Bundled with Arduino IDE |
| `arduino:avr` Core | `1.8.8` | ATmega328P core + built-in `SPI` |
| `MCUFRIEND_kbv` | `3.0.0-Release` | 8-bit parallel TFT driver (`readID()`, `begin(0x9341)`) |
| `Adafruit GFX Library` | `2.0.1` | Graphics primitives |
| `Adafruit BusIO` | `1.17.4` | Dependency of Adafruit GFX |
| `RF24` (TMRh20) | `1.6.2` | NRF24L01(+) TX-only driver |
| `TouchScreen_kbv.{h,cpp}` | Local copy (MIT) | Copied from `MCUFRIEND_kbv` `3.0.0-Release` examples |

**Final compiled & uploaded footprint (`arduino:avr:uno`, `exit code 0`):**
- **Flash:** `30,672 bytes` (**95%**) of `32,256 bytes` (`1,584 bytes` free)
- **Global SRAM:** `667 bytes` (**32%**) of `2,048 bytes` (`1,381 bytes` free)
- **Uploaded port:** `COM5` (`avrdude 8.0-arduino.1`, verified signature `1E 95 0F`)

---

## 10. Friend's Hardware Setup & Assembly Checklist

Follow these steps **in order** before applying power:

1. [ ] **Keep power OFF** (USB cable unplugged) during all mechanical assembly and wiring.
2. [ ] **Inspect `SHD-001` SD slot:** Confirm **no SD/microSD card is inserted**.
3. [ ] **Seat `SHD-001` cleanly** on the Arduino UNO (use a stacking/pass-through header if tapping `D10`–`D13` and `A5` directly, and double-check zero shifted or bent pins).
4. [ ] **Check NRF24L01 power FIRST:**
   - [ ] Confirm you are using a **regulated `3.3 V` supply** (recommended: AMS1117-3.3 NRF24L01 base adapter module).
   - [ ] **Double-check `VCC` is NOT connected to `5 V`.**
   - [ ] Confirm **`10 µF` + `100 nF` decoupling capacitors** are installed across `VCC` and `GND` near the radio.
   - [ ] Confirm **common `GND`** connects the 3.3 V supply, NRF24L01 `GND`, and UNO `GND`.
5. [ ] **Wire NRF24L01 signal pins** (keep jumper wires short, ideally `< 15 cm`):
   - [ ] `CE` (pin 3) → UNO **`A5`**
   - [ ] `CSN` (pin 4) → UNO **`D10`**
   - [ ] `SCK` (pin 5) → UNO **`D13`** (or ICSP pin `3`)
   - [ ] `MOSI` (pin 6) → UNO **`D11`** (or ICSP pin `4`)
   - [ ] `MISO` (pin 7) → UNO **`D12`** (or ICSP pin `1`)
   - [ ] `IRQ` (pin 8) → leave unconnected
6. [ ] **Connect USB cable** and open Serial Monitor at **`115200` baud** (close Serial Monitor before uploading firmware).
7. [ ] **Verify boot output:**
   - [ ] Banner prints `UNO-CTRL-01 (v0.1.0-demo)`.
   - [ ] TFT Home Dashboard renders cleanly (`320×240` landscape, no clipping/inversion).
   - [ ] Check `[RF24]` line: should say `Init OK | ch=108 rate=250k addr=SST01 pkt=13B ACK=ON` once NRF24L01 is wired. *(If `Init FAILED`, re-check 3.3 V power, common GND, SPI wires, and that `SD_DO` does not contend.)*
   - [ ] Check `[TOUCH]` line: if `Not detected`, verify visually whether your shield physically has a resistive touch panel (`4-wire` flex tail on glass edge).
8. [ ] **Record any new hardware findings:** Note whether NRF24L01 initializes cleanly, whether `SD_DO` causes SPI contention, and (if a touch panel is present) run `firmware/touch-controller-test/touch-controller-test.ino` and update Section 4 with the real printed values.
