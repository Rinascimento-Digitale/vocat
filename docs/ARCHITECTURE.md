# Vocat System Architecture

```text
Legacy Intercom Handset (4+n / 1+n / Dry Contact)
  ├─ RING+ / RING-  ──► [LTV-814S Optocoupler] ──► GPIO2 (RING_SENSE_N)
  ├─ OPEN_A / OPEN_B ◄── [TLP241A PhotoMOS NO] ◄── GPIO4 (OPEN_DRV)
  └─ MUTE_A / MUTE_B ◄── [AQY414EH PhotoMOS NC] ◄── GPIO5 (MUTE_DRV)
                               │
                        [ESP32-C6-MINI-1]
                         Wi-Fi only (btStop)
                        /                 \
        LAN HTTP + mDNS                     WSS TLS (443)
     (_vocat._tcp.local.)                         │
             │                             [vocat-cloud (Go)]
      [Home Assistant]                    + Embedded Mobile PWA
```

## Core Firmware State Machine (`vocat_intercom`)

1. **Profile-based Ring Detection (`IntercomDriver`)**:
   - `analog_4n`: Debounces 50 Hz AC buzzer signals using an envelope hold window (180 ms hold, 60 ms confirm) so AC zero-crossings are merged into a single clean ring event.
   - `electronic_1n`: Handles pulsed electronic call tones (25 ms confirm, 300 ms hold) common on Urmet 1133/15 and Elvox Giotto handsets.
   - `generic_dry`: Simple debounced dry-contact or DC doorbell trigger (40 ms confirm, 150 ms hold).
   - `demo`: Software-simulated intercom for bench testing without wiring.
2. **Door Release with Coil Protection**:
   - Triggered via `/api/v1/command` (`{"open": true, "pulse_ms": 800}`) or automatically via Ring-to-Open.
   - Pulse duration is strictly clamped to `[200, 5000]` ms.
   - Enforces a minimum cooldown (`2000` ms) between pulses to protect the building's electric lock solenoid from overheating.
3. **Ring-to-Open (RTO)**:
   - Armable for a configurable window (default 15 minutes, max 12 hours) for couriers, guests, or short-term rentals.
   - Supports **single-use mode** (auto-disarms after the first unlocked call) and **continuous mode** (unlocks every call until the timer expires).
   - Configurable delay (`rto_delay_ms`, default 1000 ms) between ring detection and door release so the visitor hears the latch cleanly.
4. **Fail-Safe Ringer Mute**:
   - Opens the normally-closed `AQY414EH` contact in series with the handset buzzer while keeping `RING+ / RING-` sensing active upstream.
   - If Vocat loses power or resets, the contact closes automatically so the apartment never misses a call.

## Local HTTP API (Port 80)

- `GET /api/v1/state` — Returns JSON state (`device_id`, `driver`, `ringing`, `door_opening`, `mute_ringer`, `rto_enabled`, `rto_single_use`, `rto_remaining_s`, `pulse_ms`, `rto_delay_ms`, `ring_count`, `open_count`, `uptime_s`).
- `POST /api/v1/command` — Accepts any subset of:
  - `{"open": true, "pulse_ms": 800}`
  - `{"mute_ringer": true}`
  - `{"rto_enabled": true, "rto_window_s": 900, "rto_single_use": true}`
  - `{"driver": "analog_4n"}`
  - `{"simulate_ring": true}` (demo / diagnostic trigger)
