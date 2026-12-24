# Vocat v1 — Schematic Architecture Notes

## 1. Power Domain (Digital Side)

```text
USB-C VBUS (5V) ──[SS34]──┐
                          ├──► [TPS560430YFDBVR Buck] ──► 3V3_DIG (600 mA max)
AUX_VIN (5-24V) ──[SS34]──┘    (4.7 uH inductor, 22 uF X5R output cap)
  + SMBJ24A TVS + 500mA PPTC
```

- Reverse-polarity and over-voltage protection via `SS34` Schottky OR-ing diodes, `SMBJ24A` TVS, and 500 mA resettable polyfuse (`MF-MSMF050`).
- `CC1` and `CC2` on USB-C each pulled to `GND` via `5.1 kOhm` 1% resistors for reliable 5V sourcing from USB-C PD chargers.

## 2. Isolated Ring Detection (`RING+ / RING-`)

```text
RING+ ──[2.2k 0.5W]──┬──► LTV-814S LED (anti-parallel) ──┐
                     │                                   │
                 [SMBJ24CA]                              │
                     │                                   │
RING- ───────────────┴───────────────────────────────────┘

3V3_DIG ──[10k]──┬──► GPIO2 (RING_SENSE_N)
                 ├──[100nF]── GND (RC glitch filter; 50 Hz envelope handled in firmware)
                 └── Collector of LTV-814S (Emitter -> GND)
```

- Anti-parallel input LEDs inside `LTV-814S` detect both **AC buzzers (12V AC 50 Hz)** and **DC/electronic call signals** regardless of wire polarity.
- Firmware samples `RING_SENSE_N` with a configurable AC envelope window (40 ms for 50 Hz AC, 25 ms for electronic pulses) so zero-crossings never produce false retriggers.

## 3. Isolated Door Release (`OPEN_A / OPEN_B`)

```text
GPIO4 (OPEN_DRV) ──[330R]──► TLP241A LED Anode (Cathode -> GND)
  + [100k] pulldown on GPIO4 (guarantees OFF during MCU boot/reset)

OPEN_A ──► TLP241A Output Pin 4 (60V / 2A PhotoMOS NO)
OPEN_B ──► TLP241A Output Pin 6
```

- Non-polarized MOSFET output handles both AC and DC electric strikes / lock-release relays up to 2A continuous.
- Hardware pulldown on `GPIO4` prevents accidental door unlocking during power-on reset or firmware OTA reboot.

## 4. Fail-Safe Ringer Mute (`MUTE_A / MUTE_B`)

```text
GPIO5 (MUTE_DRV) ──[330R]──► AQY414EH LED Anode (Cathode -> GND)
  + [100k] pulldown on GPIO5 (guarantees CLOSED / unmuted during boot/power loss)

MUTE_A ──► AQY414EH Output Pin 3 (400V / 120mA PhotoMOS NC)
MUTE_B ──► AQY414EH Output Pin 4
```

- Wired in series with the handset buzzer/speaker call wire (optional — if unused, leave `MUTE_A/B` unconnected).
- Because `AQY414EH` is Normally-Closed (Form B), if Vocat loses power or Wi-Fi fails, the physical intercom ringer continues to operate normally.
