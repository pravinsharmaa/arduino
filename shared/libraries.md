# Approved Shared Libraries Registry

Central registry of external libraries approved for use across products in this workspace.

> **Current Status:** `MCUFRIEND_kbv`, `Adafruit GFX Library`, `Adafruit BusIO`, and `RF24` are installed locally (gitignored `libraries/`). No other third-party libraries are approved yet.

## Policy

1. Do not add third-party libraries speculatively. Wait until hardware identification confirms the exact peripheral IC or protocol.
2. When introducing a library, record:
   - Exact library name and repository URL
   - Pinned version
   - License
   - Supported MCU architectures
   - Which project(s) depend on it
   - Known RAM/Flash footprint notes (especially for ATmega328P)
3. Avoid unmaintained forks when a well-supported upstream library exists.

## Approved Libraries

| Library Name | Pinned Version | License | Target MCUs | Purpose | Dependent Projects | Notes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `MCUFRIEND_kbv` | `3.0.0-Release` | See upstream | `*` (AVR ATmega328P tested) | 8-bit parallel UNO TFT shield driver (`readID()`, `begin(0x9341)`) | `smart-shooting-training-system` (display & controller apps) | Installed in gitignored `libraries/`. Includes bundled MIT-licensed `TouchScreen_kbv.{h,cpp}` example helper. |
| `Adafruit GFX Library` | `2.0.1` | See upstream | `*` | Core graphics primitives required by `MCUFRIEND_kbv` | `smart-shooting-training-system` (all display sketches) | Depends on `Adafruit BusIO`. |
| `Adafruit BusIO` | `1.17.4` | See upstream | `*` | Transitive dependency of `Adafruit GFX Library` | `smart-shooting-training-system` (transitive) | Installed automatically by `arduino-cli`. |
| `RF24` (TMRh20) | `1.6.2` | See upstream | `*` (AVR ATmega328P compiled) | NRF24L01(+) wireless transceiver driver (TX-only in `uno-display-controller`) | `smart-shooting-training-system` (`uno-display-controller`) | Uses hardware `SPI`; `uno-display-controller` totals 95% Flash on ATmega328P. |

## Bundled Local Helpers (No Extra Install)

| Helper | Source | License | Used In | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `TouchScreen_kbv.{h,cpp}` | `MCUFRIEND_kbv` `3.0.0-Release` `examples/TouchScreen_Calibr_native/` | MIT (Ladyada / Adafruit, adapted by David Prentice) | `touch-controller-test`, `smart-shooting-interactive-console`, `uno-display-controller` | Avoids installing separate `Adafruit TouchScreen` library. |

## Measured ATmega328P Sketch Footprints (`arduino:avr:uno`)

| Sketch | Flash Usage | Global SRAM Usage |
| :--- | :--- | :--- |
| `tft-controller-test` | 4,212 B (13%) | 200 B (9%) |
| `tft-identification-test` | 18,234 B (56%) | 425 B (20%) |
| `smart-shooting-home-screen` | 19,058 B (59%) | 417 B (20%) |
| `touch-controller-test` | 26,952 B (83%) | 533 B (26%) |
| `smart-shooting-interactive-console` | 23,974 B (74%) | 449 B (21%) |
| `uno-display-controller` | 30,672 B (95%) | 667 B (32%) |

## Candidate Libraries (Pending Further Validation)

- SD card library (built-in `SD` vs. `SdFat`) — **TBD** pending SD card presence, CS pin verification, and ATmega328P Flash headroom review (`smart-shooting-interactive-console` is already at 74% Flash).
