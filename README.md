# Arduino Robotics & Automation Firmware Workspace

Scalable, multi-product embedded firmware workspace for commercial robotics, electronics, and automation products.

> **Status:** Initial workspace scaffolding. First active product (`smart-shooting-training-system`) is in the hardware identification and validation phase.

## Repository Overview

Each commercial product is isolated under `projects/` with its own firmware sketches, hardware documentation, host/companion software modules, documentation, and tests. Cross-product conventions, configurations, and verified utilities live under `shared/`.

```text
arduino/
├── README.md
├── .gitignore
├── docs/                                # Workspace-wide engineering documentation
│   ├── architecture-overview.md
│   ├── development-guidelines.md
│   └── hardware-inventory.md
├── projects/                            # Isolated product workspaces
│   └── smart-shooting-training-system/  # First product (prototype validation phase)
├── shared/                              # Reusable cross-product assets & standards
│   ├── libraries.md
│   ├── common-config/
│   └── utilities/
└── tools/                               # Helper scripts and build/flash utilities
    └── README.md
```

## Active Projects

| Project | Path | Current Phase | Target MCU (Prototype) | Status |
| :--- | :--- | :--- | :--- | :--- |
| Smart Shooting Training System | [`projects/smart-shooting-training-system/`](projects/smart-shooting-training-system/README.md) | Phase 0: Hardware Identification & Validation | ATmega328P (Arduino UNO R3-compatible) | Scaffolding |

## Supported & Planned Platforms

This workspace is designed to accommodate heterogeneous microcontroller families without forcing shared hardware assumptions across products:

- **AVR (Arduino UNO R3 / Mega / Nano)** — current prototype platform
- **ESP32 family** — planned for wireless/UI-capable products (TBD per product)
- **STM32 family** — planned for deterministic control/industrial products (TBD per product)
- Other MCU architectures as product requirements dictate

## Getting Started

1. Review workspace engineering standards in [`docs/development-guidelines.md`](docs/development-guidelines.md).
2. Review platform-level architecture principles in [`docs/architecture-overview.md`](docs/architecture-overview.md).
3. Navigate to the specific product directory under `projects/` and follow its `README.md` for toolchain and hardware setup.
4. Do not commit secrets, generated build artifacts, or unverified third-party library dumps.

## Safety Notice

Embedded projects in this workspace that interact with physical environments, sports facilities, or industrial equipment must document explicit safety boundaries before moving beyond simulation/display prototyping. For the Smart Shooting Training System, see [`projects/smart-shooting-training-system/docs/safety-requirements.md`](projects/smart-shooting-training-system/docs/safety-requirements.md).
