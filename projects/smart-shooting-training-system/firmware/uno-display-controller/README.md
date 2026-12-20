# Smart Shooting Training System — UNO Display Controller (`v0.1.0-demo`)

Standalone **Arduino UNO R3-compatible** prototype combining:

1. **6-screen dark-themed 320×240 TFT UI** (`MCUFRIEND_kbv` + `Adafruit GFX`)
2. **Debounced resistive touch input** (auto-detect + calibration gate, `TouchScreen_kbv`)
3. **NRF24L01 wireless telemetry transmitter** (TX-only via `RF24`, non-blocking, Auto-ACK stats)

> **Scope & Safety Notice:** This firmware is for **benchtop demonstration and testing only**. It contains **no** receiver, relay, firearm control, shooting authorization, live-fire range logic, or safety-critical lighting control. Never connect the NRF24L01 transmitter to safety-critical equipment.

---

## 1. Architecture & File Layout

| File | Purpose |
| :--- | :--- |
| `uno-display-controller.ino` | Main coordinator (`setup()`, non-blocking `loop()`, session timer) |
| `app_config.h` | Single source of truth: pin map, RF24 config, telemetry struct, theme, state structs |
| `display_ui.{h,cpp}` | 6 screens, press feedback, shared nav footer, partial redraws for live counters |
| `touch_input.{h,cpp}` | Resistive pin auto-detection, shared-pin restoration, debounced one-shot tap polling |
| `rf_tx.{h,cpp}` | Non-blocking `RF24` TX-only wrapper, XOR checksum, Auto-ACK success/failure tracking |
| `TouchScreen_kbv.{h,cpp}` | Unmodified local copy from `MCUFRIEND_kbv` `3.0.0-Release` example (MIT License) |

### Screens Implemented

- **Home Dashboard:** Title, live status strip (`CTRL`, `NRF`, `NODE:01`, `MODE:DEMO`), live `TX/ACK/FAIL` tile, and large navigation buttons.
- **Device Information:** Controller name (`UNO-CTRL-01`), board (`Arduino UNO / ATmega328P`), display resolution & driver ID (`0x9341` / raw `readID()`), touch status, NRF24L01 init status, firmware version.
- **Wireless Communication:** NRF status, channel (`108` / `2508 MHz`), data rate (`250 kbps`), destination address (`"SST01"`), TX attempts, ACK OK, ACK failed, last TX status (`ACK OK` / `NO ACK` / `OFFLINE` / `WAITING`), and **`RETRY`** button.
- **Demo Session:** Local UI-only Session ID, Demo Lane ID, status (`IDLE` / `RUNNING` / `PAUSED`), live `MM:SS` timer, and `START` / `PAUSE` / `STOP` buttons.
- **Diagnostics:** NRF init status, TX/ACK/FAIL stats, live `HH:MM:SS` uptime, error count, firmware version, last touch coordinates, and an interactive **Touch Test Pad**.
- **Settings:** Explicitly marks Backlight as `Fixed / N/A (unsupported)` (no fake slider), provides `-` / `+` buttons for Demo Lane (`1..10`), and displays RF configuration summary.

---

## 2. TFT & Touch Configuration

- **Display (`SHD-001`):** Red UNO shield labelled `"tftlcd for arduino uno (spiflash)"`, 8-bit parallel interface (`MCUFRIEND_kbv`), `320×240` landscape (`DISPLAY_ROTATION = 1`).
  - `readID()` returned `0xD3D3` (write-only/unreadable bus) on `COM5`, so `DisplayUi::beginTft()` explicitly falls back to **`0x9341`** (`DISPLAY_FALLBACK_ID`), matching the user-verified test.
- **Touch Status (IMPORTANT — Read Before Testing):**
  - On our `COM5` hardware test, `firmware/touch-controller-test/touch-controller-test.ino` reported **`found 0` resistive pin pairs**.
  - **No touch calibration values have been guessed.** `app_config.h` keeps:
    - `TOUCH_AUTO_DETECT_PINS 1`
    - `TOUCH_CALIBRATION_VERIFIED 0`
  - If touch hardware is confirmed on another unit/shield, run `firmware/touch-controller-test/touch-controller-test.ino`, record the real printed `XP/XM/YP/YM`, `SWAP_XY`, `TS_LEFT/RIGHT/TOP/BOTTOM`, paste them into `app_config.h`, and set `TOUCH_AUTO_DETECT_PINS 0` and `TOUCH_CALIBRATION_VERIFIED 1`.
  - If no touch panel is detected at boot, the UI cleanly shows **`NOT DETECTED`**, logs to Serial, and continues running display + NRF24L01 diagnostics normally.

---

## 3. Pin Mapping & SPI Conflict Verification

| UNO Pin | Shield Signal (`SHD-001`) | NRF24L01 Signal | Conflict / Safety Notes |
| :--- | :--- | :--- | :--- |
| `D0` / `D1` | Unused | — | Reserved for USB Serial (`115200` baud) |
| `D2`–`D7` | `LCD_D2`–`LCD_D7` | — | Occupied by TFT parallel bus |
| `D8`–`D9` | `LCD_D0`–`LCD_D1` | — | Occupied by TFT parallel bus |
| `A0`–`A4` | `LCD_RD/WR/RS/CS/RST` | — | Occupied by TFT control (`A4` blocks I2C) |
| **`A5`** (`D19`) | Unused by `MCUFRIEND_kbv` | **`CE`** | **Only completely free UNO pin** |
| **`D10`** (`PB2`/`SS`) | `SD_SS` | **`CSN`** | **CONDITIONAL: SD card slot MUST remain EMPTY** |
| **`D11`** (`PB3`/`MOSI`) | `SD_DI` | **`MOSI`** | Shared with **ICSP pin 4** — SD slot MUST be empty |
| **`D12`** (`PB4`/`MISO`) | `SD_DO` | **`MISO`** | Shared with **ICSP pin 1** — SD slot MUST be empty |
| **`D13`** (`PB5`/`SCK`) | `SD_SCK` | **`SCK`** | Shared with **ICSP pin 3** — SD slot MUST be empty |

### Hardware Compatibility Caveats & Safe Alternatives

1. **Physical access:** When `SHD-001` is plugged directly into the UNO headers, `D10`–`D13` and `A5` are physically covered unless you use a **pass-through stacking header / screw shield** or tap **`MOSI`/`MISO`/`SCK`** from the 2×3 **ICSP header** (check pin 1 dot orientation!) and tap `D10`/`A5`.
2. **SD card slot conflict:** Do **NOT** insert an SD card while NRF24L01 is connected to `D10`–`D13`. Also verify with a multimeter/test that the shield's `SD_DO` (`MISO`) line floats/tri-states when the SD slot is empty; if the shield buffers `SD_DO` continuously, SPI sharing will fail.
3. **Recommended hardware upgrade if conflict occurs or SD is needed:** Migrate to **Arduino Mega 2560** (separate hardware SPI on `D50`–`D53` completely free of the UNO shield) or **ESP32** (much more Flash/SRAM + built-in wireless).

---

## 4. NRF24L01 Transmitter Wiring & Power Warning

> **CRITICAL POWER WARNING:** **NEVER connect NRF24L01 `VCC` to `5V`!** Doing so permanently damages the module.
>
> The Arduino UNO's onboard `3.3V` pin has limited current headroom—especially when driving a TFT shield backlight and clone/PA+LNA NRF24L01+ modules (which draw 115–150 mA TX spikes). **Use a dedicated regulated 3.3 V supply** (such as an AMS1117-3.3 NRF24L01 base adapter module) with **`10 µF` electrolytic + `100 nF` ceramic decoupling capacitors** placed directly across `VCC` and `GND` near the radio, and **tie `GND` to Arduino UNO `GND`**.

| NRF24L01 Pin | Connection | Notes |
| :--- | :--- | :--- |
| `VCC` (pin 2) | **Regulated 3.3 V ONLY** | Never 5 V; add 10 µF + 100 nF decoupling |
| `GND` (pin 1) | Common `GND` with UNO | Required for signal reference |
| `CE` (pin 3) | UNO `A5` | Radio TX enable |
| `CSN` (pin 4) | UNO `D10` (`SS`) | Conditional on empty SD slot |
| `SCK` (pin 5) | UNO `D13` / ICSP pin 3 | Hardware SPI clock |
| `MOSI` (pin 6) | UNO `D11` / ICSP pin 4 | Hardware SPI MOSI |
| `MISO` (pin 7) | UNO `D12` / ICSP pin 1 | Hardware SPI MISO |
| `IRQ` (pin 8) | Unconnected | Not used by polling TX driver |

*(Standard Nordic `NRF24L01+` logic inputs are 5 V tolerant when `VCC` is 3.3 V; verify third-party clone datasheets if unsure.)*

---

## 5. Radio Configuration & Telemetry Packet Format (For Future Receiver)

### Radio Parameters

| Parameter | Value |
| :--- | :--- |
| Role | Transmitter only (`stopListening()`) |
| Channel | `108` (`2508 MHz`, above Wi-Fi ch 1–11) |
| Data Rate | `RF24_250KBPS` (250 kbps) |
| PA Level | `RF24_PA_LOW` |
| Auto-ACK | Enabled (`setAutoAck(true)`) |
| Retries | `setRetries(5, 15)` (1500 µs delay, 15 retries) |
| Address Width / Pipe | 5 bytes: `{'S','S','T','0','1'}` (`0x53 0x53 0x54 0x30 0x31`) |
| Payload Size | Fixed `13 bytes` |
| TX Interval | `2000 ms` (non-blocking `millis()`) |

### `DemoTelemetryPacket` Layout (13 bytes, packed, little-endian on AVR)

| Byte Offset | Field | Type | Description |
| :--- | :--- | :--- | :--- |
| `0` | `version` | `uint8_t` | Protocol version (`0x01`) |
| `1` | `nodeId` | `uint8_t` | Transmitter node ID (`0x01`) |
| `2..3` | `seqNumber` | `uint16_t` | Incrementing TX attempt sequence number |
| `4..7` | `uptimeMs` | `uint32_t` | Sender `millis()` uptime |
| `8..9` | `demoSessionId` | `uint16_t` | Local demo session counter |
| `10` | `demoLaneId` | `uint8_t` | Selected demo lane (`1..10`) |
| `11` | `demoStatusFlags` | `uint8_t` | Bit 0: running, Bit 1: paused, Bit 2: touch ready, Bit 3: touch calibrated, Bits 4–7: `0` |
| `12` | `checksum` | `uint8_t` | XOR of bytes `0..11` |

> **ACK Accuracy Rule:** `rf.write()` returns `true` **only** when the receiver returns a hardware Auto-ACK packet. With no receiver powered on, `ACK OK` will remain `0`, `ACK Failed` will increment every 2 seconds, and `Last Status` will honestly report `NO ACK`.

---

## 6. Library Requirements (Exact Tested Versions)

| Library | Version | Notes |
| :--- | :--- | :--- |
| `MCUFRIEND_kbv` | `3.0.0-Release` | 8-bit parallel TFT shield driver |
| `Adafruit GFX Library` | `2.0.1` | Core graphics library |
| `Adafruit BusIO` | `1.17.4` | Dependency of Adafruit GFX |
| `RF24` (TMRh20) | `1.6.2` | NRF24L01(+) radio driver |
| `SPI` | Built-in (`arduino:avr 1.8.8`) | Hardware SPI |
| `TouchScreen_kbv.{h,cpp}` | Local copy (MIT) | Bundled inside this folder |

---

## 7. Compilation & Upload Instructions

### Using `arduino-cli` (bundled with Arduino IDE)

```powershell
$cli = "C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
$sketch = "c:\Users\Pravin\Documents\arduino\projects\smart-shooting-training-system\firmware\uno-display-controller"

# Compile
& $cli compile --fqbn arduino:avr:uno $sketch

# Upload (close Serial Monitor first!)
& $cli upload -p COM5 --fqbn arduino:avr:uno $sketch

# Serial Monitor (115200 baud)
& $cli monitor -p COM5 -c baudrate=115200
```

### Measured Resource Usage (`arduino:avr:uno`)

- **Flash:** `30,672 bytes` (**95%**) of `32,256 bytes` (`1,584 bytes` free)
- **Global SRAM:** `667 bytes` (**32%**) of `2,048 bytes` (`1,381 bytes` free)

---

## 8. Manual Testing Checklist

1. **Power-off check:** Verify **no SD card** is in `SHD-001`. Verify NRF24L01 `VCC` is connected to **regulated 3.3 V (NOT 5 V)** with decoupling capacitors and common `GND`.
2. **Boot test (Serial `115200` baud):**
   - Confirm banner prints `UNO-CTRL-01 (v0.1.0-demo)`.
   - Check `[TOUCH]` status line (`Ready` vs `Not detected`).
   - Check `[RF24]` status line (`Init OK` vs `Init FAILED`).
3. **Resilience test (NRF unplugged):** Unplug NRF24L01 `VCC`, reset UNO, verify the TFT Home Dashboard still renders cleanly and displays **`NRF:ERR`** without hanging.
4. **Screen & touch test** *(once touch panel & calibration are verified)*:
   - Open all 5 sub-screens from Home (`DEMO SESSION`, `WIRELESS`, `DEVICE INFO`, `DIAGNOSTICS`, `SETTINGS`).
   - Verify `< BACK` and `HOME` return properly with no double-triggering.
   - On `DEMO SESSION`: test `START` (timer ticks), `PAUSE` (timer pauses), `STOP` (resets to `IDLE` / `00:00`).
   - On `SETTINGS`: confirm Backlight says `Fixed / N/A`, and `-`/`+` updates Demo Lane (`1..10`).
   - On `DIAGNOSTICS`: drag inside `TOUCH TEST PAD` to verify crosshair tracking and live uptime.
5. **Wireless TX test (NRF connected, no receiver yet):**
   - Confirm `WIRELESS` shows `INITIALIZED`, `TX Attempts` increments every ~2 s, `ACK OK` stays `0`, `ACK Failed` increments, and `Last Status` displays **`NO ACK`** (matching Serial log).
   - Tap `RETRY` on `WIRELESS` after reconnecting NRF power to verify re-initialization.

---

## 9. Known Limitations

1. **ATmega328P Flash headroom is 95% full (`1,584 bytes` remaining).** Do not add SD logging, extra fonts, or additional libraries on UNO without first optimizing or migrating to **Mega 2560 / ESP32 / STM32**.
2. **Touch hardware unconfirmed on `COM5`:** Last test returned `found 0` resistive pairs. Touch constants remain placeholders (`TOUCH_CALIBRATION_VERIFIED = 0`) until a working touch panel is verified with `touch-controller-test.ino`.
3. **Write-only TFT readback (`0xD3D3`):** Display relies on the verified `0x9341` driver fallback.
4. **Shared `D10`–`D13` SPI lines:** SD card slot must remain empty when NRF24L01 is attached; shield `SD_DO` contention has not yet been electrically verified.
5. **Fixed backlight:** Brightness adjustment is not supported by `SHD-001` and is honestly marked `Fixed / N/A` on the Settings screen.
6. **No receiver implemented:** Without a peer listening on channel `108` / address `"SST01"`, all packets will report `NO ACK`.
7. **Compiler warnings:** Project source files compile with **zero warnings**; upstream warnings appear only in `TouchScreen_kbv.cpp`, `MCUFRIEND_kbv.cpp`, and AVR `new.cpp`.
