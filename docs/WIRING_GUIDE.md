# Vocat Wiring Guide — Legacy Intercom Handsets

> **Important:** Vocat connects **strictly in parallel** to the terminals inside your own apartment handset. Never disconnect common riser wires that feed other apartments, and never tap power from the intercom audio bus.

## Common 4+n Analog Handsets (Italy & Europe)

Use the `analog_4n` profile for classic AC buzzer handsets (typically 12V AC) and `electronic_1n` for electronic-tone handsets.

| Brand / Model | Common (GND) | Ring / Call Terminal | Door Release Terminal | Vocat `RING+ / RING-` | Vocat `OPEN_A / OPEN_B` |
|---|---|---|---|---|---|
| **Urmet 1130 / 1130-16** | `6` (bridged to `10`) | `7` (buzzer) | `9` | `7` and `6` | `9` and `6` |
| **Urmet 1133 / 1133-15** | `6` (bridged to `10`) | `CA` (electronic call) | `9` | `CA` and `6` | `9` and `6` |
| **Bticino Terraneo 600 / 600WS** | `3` | `6` (buzzer) | `T` (or `5` on some kits) | `6` and `3` | `T` and `3` |
| **Elvox 620R / 8870 / 900** | `3` (or `4/5` bridged) | `6` | `7` | `6` and `3` | `7` and `3` |
| **Comelit 2603U / 2703U** | `C` / `2` | `S` | `P1` | `S` and `C` | `P1` and `C` |
| **Farfisa PT510 / EX320** | `3` | `6` | `5` | `6` and `3` | `5` and `3` |

*Note: On Urmet 1130/1133 and some Elvox/Terraneo models, verify with a multimeter whether the door release closes to `6`/`3` (common) or to a separate terminal (`10` / `T1-T2`). Because `OPEN_A / OPEN_B` is a floating isolated PhotoMOS contact, simply wire it directly across the two legs of the existing physical door-release pushbutton!*

## Optional Fail-Safe Ringer Mute (`MUTE_A / MUTE_B`)

To silence the physical buzzer at night while still receiving notifications on Home Assistant / phone:
1. Keep Vocat `RING+` connected to the incoming building call wire **before** the mute switch.
2. Disconnect the internal buzzer wire from the call terminal and route it through `MUTE_A` → `MUTE_B`.
3. Because `MUTE_A / MUTE_B` is Normally-Closed (NC), the physical buzzer works normally whenever Vocat is unpowered.

## Roadmap: 2-Wire Digital Bus Systems

2-wire systems (Bticino SCS, Urmet 2Voice, Comelit Simplebus) modulate audio, call, and unlock telegrams on a 24–48V DC bus. Vocat v1 focuses on **4+n / 1+n / dry-contact** systems (the vast majority of legacy apartment intercoms); `GPIO6` (`AUX_IN`) is reserved for an optional Phase-2 bus comparator add-on.
