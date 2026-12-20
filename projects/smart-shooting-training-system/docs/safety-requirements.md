# Safety Requirements — Smart Shooting Training System

> [!IMPORTANT]
> This product domain relates to shooting academies, sports institutions, and training facilities. Strict separation between non-safety software/display prototyping and any physical range or safety-critical control is mandatory.

## 1. Current Safety Classification & Scope

**Current Stage (Phase 0 – Phase 1):** Non-safety-critical benchtop prototype and **display/simulation only**.

### Strictly Prohibited in Current Firmware & Prototypes

Firmware in this repository **must not** implement, simulate as physical outputs, or control any of the following:

- Live-fire range controls.
- Firearm-related control mechanisms or electromechanical actuators.
- Automatic shooting authorization, lane release, or firing-permission logic.
- Safety-critical red/green range status signals or interlock indicators.

## 2. Electrical & Lab Bench Safety (Prototype Hardware)

- **Power & Voltage Verification:** Do not connect external high-power loads or unverified 5 V/3.3 V peripherals to `MCU-001` or `SHD-001`.
- **Shield Inspection First:** Visually verify `SHD-001` alignment with `MCU-001` headers (no shifted pins or bent leads) and confirm power-to-ground continuity before energizing via USB.
- **No Arbitrary Pin Driving:** Do not run sketches that aggressively drive unknown TFT shield pins as outputs until the bus topology (parallel vs. SPI) is confirmed, to avoid bus contention with onboard buffers or SD card lines.
- **ESD Handling:** Handle the Arduino board and TFT shield using standard electrostatic discharge precautions.

## 3. Fail-Safe Design Principles (For Future Phases)

Before any future milestone considers interfacing with facility hardware beyond benchtop displays/simulations:

1. **Formal Hazard Analysis:** Complete a documented risk assessment (e.g., FMEA / functional safety review) approved by qualified engineers and domain stakeholders.
2. **Independent Hardware Safety:** Software on a general-purpose MCU (especially an Arduino UNO-compatible hobbyist board) must **never** be the sole barrier preventing unsafe conditions. Safety interlocks require dedicated, certified, fail-safe hardware independent of application firmware.
3. **Human-in-the-Loop Control:** Facility operations and range authorization remain strictly under qualified human range officers' control unless formally certified otherwise.
4. **Power-On & Fault State:** Any future non-safety peripheral outputs must default to an inactive, de-energized, high-impedance safe state on reset, brownout, or watchdog timeout.
5. **Change Control:** Safety-relevant code requires explicit design review, traceability to approved requirements, and hardware-in-the-loop verification records.

## 4. Open Safety & Compliance Items (TBD)

- Applicable sports facility / national / regional safety standards — **TBD**
- Electrical safety & EMC compliance requirements (e.g., CE/FCC/BIS as applicable to target markets) — **TBD**
- Mechanical enclosure & environmental protection requirements — **TBD**
