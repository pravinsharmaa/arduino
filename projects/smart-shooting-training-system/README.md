# Smart Shooting Training System

Electronic training and range-management platform intended for shooting academies, sports institutions, and training facilities.

> **Phase 0 — Hardware Identification & Validation:** This project is currently limited to display hardware identification, display rendering experiments, and simulated training-console information. **No** live-fire range controls, firearm-related control mechanisms, automatic shooting authorization, or safety-critical red/green range signals are implemented or authorized at this stage.

## 1. Product Overview

The Smart Shooting Training System aims to provide structured, modular training console capabilities and facility management tooling for institutional shooting sports environments. Exact commercial feature sets, sensor integrations, communication protocols, and target production hardware are being defined iteratively.

## 2. Current Prototype Hardware

| Component | Summary | Status |
| :--- | :--- | :--- |
| MCU Board | Arduino UNO R3-compatible (ATmega328P, 5 V, 32 KB Flash / 2 KB SRAM) | Known (exact revision & USB-serial IC: TBD) |
| Display Shield | Arduino-compatible TFT LCD shield with onboard SD card slot | Controller ID, interface, resolution, touch: **TBD** |

See [`hardware/components.md`](hardware/components.md) and [`hardware/pin-mapping.md`](hardware/pin-mapping.md) for details.

## 3. Directory Structure

```text
smart-shooting-training-system/
├── README.md
├── firmware/
│   ├── tft-controller-test/
│   │   └── tft-controller-test.ino       # Safe, controller-agnostic diagnostic skeleton
│   └── smart-shooting-console/
│       └── smart-shooting-console.ino    # Simulated training-console firmware skeleton
├── hardware/
│   ├── components.md                     # Known & TBD prototype BOM/specs
│   ├── pin-mapping.md                    # Verified & TBD pin assignments
│   └── wiring-diagrams/                  # Schematics, photos, shield pinout captures
├── software/
│   ├── display/                          # Display layout/protocol specs or host assets
│   ├── communication/                    # Host/console communication protocol & tools
│   └── device-management/                # Provisioning, diagnostics, config utilities
├── docs/
│   ├── requirements.md                   # Functional & non-functional requirements
│   ├── architecture.md                   # Firmware architecture proposal
│   ├── safety-requirements.md            # Explicit safety boundaries & constraints
│   └── development-roadmap.md            # Phases, testing & integration strategy
└── tests/                                # Test plans, simulated logs, verification assets
```

## 4. Current Firmware Sketches

- **`firmware/tft-controller-test/`**: Initial diagnostic sketch for identifying the UNO-compatible board environment and documenting the pre-validation checklist before running a controller ID probe. Assumes no specific display controller or external library.
- **`firmware/smart-shooting-console/`**: Initial application skeleton emitting simulated training-console status over Serial (no display driver dependency yet, no range-control logic).

## 5. Toolchain & Build Prerequisites

- **IDE / CLI:** Arduino IDE 2.x or `arduino-cli` (exact version used: TBD)
- **Board Package:** Arduino AVR Boards (`arduino:avr:uno`)
- **Serial Baud Rate:** `115200` (default for diagnostic/simulation skeletons)
- **External Libraries:** None required currently. See [`../../shared/libraries.md`](../../shared/libraries.md).

## 6. Next Milestone

Physically inspect and document the TFT LCD shield (`SHD-001`), confirm its bus topology and pinout, run a read-only display controller identification check, update `hardware/pin-mapping.md` and `hardware/components.md`, and then select the minimal verified display driver library.
