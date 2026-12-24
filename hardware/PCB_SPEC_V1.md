# Vocat v1 — Universal Isolated Intercom PCB Specification

## Design Goals

1. **Single compact PCB (`44.0 × 28.0 mm`)** thin enough to tuck inside a classic wall handset (Urmet 1130/1133, Terraneo 600, Elvox 620R) or behind it in a standard Italian 503 flush box.
2. **Complete galvanic isolation (> 2.5 kVrms)** between the ESP32-C6 digital domain and the apartment intercom terminals:
   - `RING+ / RING-`: Bi-directional AC/DC optocoupler (`LTV-814S`) with bi-directional TVS (`SMBJ24CA`) and series current limiting (2.2 kOhm, 0.5W pulse-rated), supporting 8–24V AC buzzers, electronic call tones, and DC doorbells.
   - `OPEN_A / OPEN_B`: Normally-Open PhotoMOS solid-state relay (`TLP241A`, 40V / 2A continuous, 6A peak, < 0.1 Ohm Ron) — completely silent, non-polarized, zero mechanical wear, safe for AC or DC door-release loops.
   - `MUTE_A / MUTE_B`: Normally-Closed PhotoMOS (`AQY414EH`, 400V / 120mA) placed in series with the handset buzzer/speaker call wire. When Vocat is unpowered or unplugged, the contact remains closed so the physical intercom rings normally (**fail-safe**).
3. **Wi-Fi Only (No BLE)**: Uses `ESP32-C6-MINI-1-N4` with Bluetooth radio permanently disabled in firmware (`btStop()`) to avoid Bluetooth SIG qualification overhead.
4. **Dual-Input Power**:
   - Primary: USB-C 5V (with `CC1/CC2` 5.1 kOhm pulldowns and ESD protection).
   - Auxiliary: 5–24V DC input (`TPS560430YFDBVR` synchronous buck -> 3.3V) for installations with a dedicated low-voltage supply in the wall box. **Never** powered by parasitic scavenging off the shared building audio line.
5. **EU RED / CRA Ready**: Hardware supports Secure Boot v2 + Flash Encryption with user-programmable `KEY1` BYOK slot.

## GPIO Allocation (`ESP32-C6-MINI-1-N4`)

| GPIO | Signal | Direction | Description |
|---|---|---|---|
| GPIO2 | `RING_SENSE_N` | Input (pull-up) | Active-low output from `LTV-814S` optocoupler |
| GPIO4 | `OPEN_DRV` | Output (active-high) | Drives `TLP241A` NO PhotoMOS for door release |
| GPIO5 | `MUTE_DRV` | Output (active-high) | Drives `AQY414EH` NC PhotoMOS (HIGH = opens contact = mutes physical ringer) |
| GPIO6 | `AUX_IN` | Input (pull-up) | Optional expansion / future 2-wire bus comparator input |
| GPIO7 | `STATUS_LED` | Output | Status indicator LED (active-high) |
| GPIO9 | `BOOT_BTN` | Input | Factory reset / SoftAP onboarding trigger (hold 5 s) |
| GPIO12 / GPIO13 | `USB_D- / USB_D+` | I/O | Native USB-Serial/JTAG flashing & console |

## Mechanical & Clearance Rules

- **Board size**: `44.0 × 28.0 mm`, 2-layer FR-4, 1.6 mm thickness, 1 oz copper.
- **Isolation moat**: Minimum `2.5 mm` creepage/clearance slot between the ESP32-C6 ground plane and the intercom terminal domain (`RING`, `OPEN`, `MUTE`).
- **Antenna keep-out**: `ESP32-C6-MINI-1` PCB antenna placed on the `-X` edge opposite the terminal block with full copper keep-out on both layers.
- **Connectors**:
  - `-X` edge: USB-C receptacle (centered)
  - `+X` edge: 6-pin 3.5 mm removable screw terminal (`RING+`, `RING-`, `OPEN_A`, `OPEN_B`, `MUTE_A`, `MUTE_B`) + optional 2-pin 5–24V DC header.
