# Vocat v1 — Prototype Bill of Materials (BOM)

Hand-solderable breadboard / perfboard prototype for testing Vocat on a legacy 4+n or 1+n intercom handset before ordering the assembled SMT PCB.

## Core Components (Target Prototype Cost: ~14–18 EUR)

| Qty | Component | Purpose | Typical Cost (EUR) |
|---:|---|---|---:|
| 1 | ESP32-C6-DevKitC-1 (or ESP32-C6-MINI-1 breakout) | Wi-Fi 6 MCU (BLE disabled in firmware via `btStop()`) | 6.00 |
| 1 | LTV-814 (AC/DC bi-directional optocoupler, DIP-4) | Galvanically isolated ring detection (8–24V AC/DC) | 0.40 |
| 1 | AQY212EH or TLP241A (PhotoMOS NO SSR, 60V / 0.5–2A) | Silent, polarity-independent door release contact | 1.20 |
| 1 | AQY414EH (PhotoMOS NC SSR, 400V / 120mA) or G6K-2F-Y 3V relay | Fail-safe ringer mute (stays closed when unpowered) | 1.80 |
| 1 | SMBJ24CA (Bi-directional TVS diode, 24V) | Surge / inductive kickback protection on RING input | 0.20 |
| 1 | 2.2 kOhm 1/2W resistor + 10 uF 16V capacitor | Current limiter & 50 Hz envelope filter on optocoupler | 0.25 |
| 2 | 330 Ohm 1/4W resistors | LED drive current limiters for PhotoMOS outputs | 0.10 |
| 1 | 6-pin removable screw terminal (KF2EDG-3.5mm) | Solderless parallel wiring to handset terminals | 0.60 |
| 1 | 5V USB-C power adapter (or 5–24V DC buck module) | Dedicated power (never loads the building call bus) | 3.00 |
| 1 | 3D-printed enclosure (`enclosure/vocat_proto_case.stl`) | Compact `48 × 32 × 14 mm` case (fits in handset or 503 box) | 0.80 |

## Optional Bench Test Rig

- 12V AC bell transformer (or 12V DC bench supply) + momentary push-button to simulate the building call button.
- LED + 1 kOhm resistor across `OPEN_A / OPEN_B` to verify door-release pulse duration and coil-protection cooldown.
