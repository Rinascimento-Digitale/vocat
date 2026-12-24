# Vocat — EU Compliance & Safety Checklist

## 1. Radio & EMC (RED 2014/53/EU + EN 18031-1)

- **Pre-certified Radio Module**: `ESP32-C6-MINI-1-N4` (CE RED certified for 2.4 GHz Wi-Fi).
- **Wi-Fi Only**: Bluetooth/BLE is permanently disabled in firmware (`btStop()`), eliminating Bluetooth SIG listing requirements.
- **RED EN 18031-1 (Cybersecurity)**:
  - No default shared passwords: SoftAP onboarding uses a per-device random WPA2 passphrase printed on the QR label.
  - Local API supports optional bearer token authentication; remote cloud uplink enforces TLS 1.2+ (`wss://` on port 443).
  - Signed OTA updates with rollback protection.

## 2. Cyber Resilience Act (CRA) & User Ownership

- **Secure Boot v2 + Flash Encryption** supported with an open **`KEY1` BYOK** slot so owners can flash ESPHome or custom firmware without vendor lock-in.
- **Zero forced cloud**: 100% of core features (ring detection, door release, Ring-to-Open, fail-safe mute) work offline on the local LAN.

## 3. Electrical & Condominium Safety (LVD / SELV)

- **Extra-Low Voltage (SELV)**: All terminals operate strictly below 24V AC / 30V DC. Vocat never touches 230V AC mains directly (powered by a certified external 5V USB-C SELV adapter or 5–24V SELV supply).
- **Galvanic Isolation**: > 2.5 kVrms opto/PhotoMOS isolation barrier between the digital Wi-Fi domain and the building intercom wiring.
- **Fail-Safe Defaults**:
  - `OPEN_A / OPEN_B` defaults to **OPEN** on boot, crash, or power loss (the building door can never be left stuck open).
  - `MUTE_A / MUTE_B` defaults to **CLOSED** on power loss (the physical intercom ringer always works as fallback).
  - Hardware/firmware coil-protection limits max door-release pulse to 5 seconds and enforces a 2-second cooldown between pulses.
