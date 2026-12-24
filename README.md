# Vocat

**Open-hardware, local-first Wi-Fi retrofit module for legacy apartment intercoms.**

Part of the **Limen** home-retrofit family under Rinascimento Digitale, Vocat brings smart notifications, remote door release, timed **Ring-to-Open**, and fail-safe ringer muting to classic multi-wire building intercoms (**4+n analog** such as Urmet 1130/1133, Bticino Terraneo 600, Elvox 620R/8870, Comelit 2603U/2703U, Farfisa PT510, plus **1+n electronic** and generic dry-contact doorbells) using **one compact, galvanically isolated PCB** that installs inside the handset or a standard 503 wall box.

Each Vocat board works in **three modes** out of the box:
1. **Local / Home Assistant** — Zero cloud, zero MQTT broker required. Discovered automatically via mDNS (`_vocat._tcp.local.`).
2. **Autonomous Open-Source Cloud** — Connects directly over TLS (port 443) to your own self-hosted `docker compose` instance or a community Vocat Cloud. Ideal for apartments without a local server.
3. **Hybrid** — Instant local LAN control for Home Assistant + remote access at the same time.

> **Building Safety Notice:** Vocat wires strictly in parallel to your **in-apartment handset terminals** and maintains **> 2.5 kVrms galvanic isolation** between the Wi-Fi MCU and the building riser. It never draws power from the shared audio/call bus, never modifies common building equipment, and uses fail-safe outputs (door release defaults to **open**, ringer mute defaults to **closed / normal ringing** if power is lost). Always inspect wiring before connecting.

> **Disclaimer:** Vocat is an independent open-hardware project and is not affiliated with, endorsed by, or manufactured by Urmet, Bticino, Legrand, Vimar/Elvox, Comelit, Farfisa, or any other intercom manufacturer. Brand names are used solely to indicate compatibility.

## Repository Layout

- [`hardware/`](hardware/) — Prototype BOM, universal isolated ESP32-C6 PCB v1 specifications, schematic notes, JLCPCB BOM, and compact 3D-printable enclosure (`48 × 32 × 14 mm`).
- [`firmware/`](firmware/) — Modular C++17 firmware (`IntercomDriver` profiles for `analog_4n`, `electronic_1n`, `generic_dry`, and `demo` + `IntercomController` state machine with Ring-to-Open, coil-protection cooldown, fail-safe mute, and native Unity unit tests).
- [`cloud/`](cloud/) — Lightweight, self-hostable open-source cloud server (Go) + embedded mobile-first intercom PWA + `docker-compose.yml`.
- [`ha-integration/`](ha-integration/) — Local Home Assistant custom integration with mDNS auto-discovery (`button`, `binary_sensor`, `switch`, `sensor`, `number` entities).
- [`docs/`](docs/) — System architecture, real-world Italian/European handset wiring guide (`WIRING_GUIDE.md`), and EU CE / RED EN 18031-1 / CRA compliance checklist.

## Quickstart

### 1. Run the Open-Source Cloud locally
```bash
cd cloud
VOCAT_ALLOW_INSECURE_DEV=true go run ./cmd/vocat-cloud
# Open http://localhost:8080
```
Or with Docker:
```bash
cd cloud
docker compose up -d
```

### 2. Run Firmware Unit Tests (no hardware required)
```bash
cd firmware
pio test -e native
```

### 3. Wire a Handset Prototype
See [`hardware/PROTOTYPE_BOM.md`](hardware/PROTOTYPE_BOM.md) and [`docs/WIRING_GUIDE.md`](docs/WIRING_GUIDE.md).

## License

- Software (`firmware/`, `cloud/`, `ha-integration/`): **Apache-2.0**
- Hardware (`hardware/`): **CERN-OHL-S v2** (Strongly Reciprocal Open Hardware License)
