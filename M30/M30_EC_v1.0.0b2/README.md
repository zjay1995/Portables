# M30-EC Gas Detector Firmware — README & change log

PID Analyzers · Author: Jason Wang · PCB: **M30-01-REV K**
**Current version: 1.0.0-beta.2** (2026-11-26) · branch `claude/m30-ec-v1.0.0`
(not yet merged into `main`)

One firmware for the M30 portable detector with any of **21 electrochemical
(EC) / LEL / O2 sensors**. Which sensor, which build mode and the version
number are all set in **one file: `BuildConfig.h`**.

> **Status:** compiled and tested on a PC (all 21 sensors × PROD/DEV),
> **not yet verified on a real unit**. After flashing, **recalibrate**
> (Cal Zero, then span).

---

## 1. Quick start

1. Open `M30_EC_v1.0.0b2.ino` in the Arduino IDE and set **Tools** exactly
   as in **§2 Upload settings**.
2. Open the `BuildConfig.h` tab and set:
   - **Section 1** `SENSOR_PROFILE` — the fitted sensor (table in §6).
   - **Section 2** `BUILD_MODE` — `BUILD_PROD` or `BUILD_DEV` (§5).
3. Compile and upload.
4. On the unit: **DOWN → Cal Zero** (zero air), choose the cal gas value,
   **Cal Gas** (span gas), wait for a stable reading each time, press **S**.
   Expect `CAL PASSED`.

## 2. Upload settings (Arduino IDE → Tools)

Known-good on **M30-01-REV K** (Arduino IDE 1.8). Rows in **bold** are the
settings that were different on a setup that failed (2026-12-02: uploaded
fine, then rebooted in a loop with a blank display).

| Setting | ✅ Use this | ❌ Seen on the failing setup |
|---|---|---|
| ESP32 board package (Boards Manager) | esp32 by Espressif **1.0.3** — do not update to 2.x/3.x | 1.0.x (exact version not yet confirmed) |
| Board | ESP32 Dev Module | ESP32 Dev Module |
| Upload Speed | 921600 (460800 if upload fails) | 921600 |
| CPU Frequency | 240MHz (WiFi/BT) | 240MHz (WiFi/BT) |
| **Flash Frequency** | **40MHz** | **80MHz** |
| **Flash Mode** | **DIO** | **QIO** |
| Flash Size | 4MB (32Mb) | 4MB (32Mb) |
| **Partition Scheme** | **No OTA (2MB APP/2MB SPIFFS)** | **Huge APP (3MB No OTA/1MB SPIFFS)** |
| Core Debug Level | None ("Verbose" when chasing a crash) | None |
| PSRAM | Disabled | Disabled |
| Erase All Flash Before Sketch Upload | Enabled once when switching settings, then Disabled | — |

**Symptom of wrong settings:** upload succeeds, then the serial monitor
repeats `rst:0x3 (SW_RESET),boot:0x13 … entry 0x400806a8` and the display
stays blank. The firmware's first line (`Firmware: M30-EC v…`) never
appears, so the board resets before the firmware starts. Most likely cause:
**Flash Mode QIO** (use DIO). Retest on that setup is pending (§9).

Compile warnings `EEPROM_GAS_..._TC_OFFSET = 999 … truncated` are known and
harmless (old unused settings).

## 3. Folder layout

```
M30/M30_EC_v1.0.0b2/
  M30_EC_v1.0.0b2.ino   main sketch
  BuildConfig.h         THE settings file (sensor, mode, switches, version)
  README.md             this file (manual + change history)
  *.cpp                 menus/screens, EEPROM settings, logging, globals
  inc/                  internal headers (calibration, ADC, buttons, menus, simulator)
  inc/sensors/          one profile per sensor + EC_TEMPLATE.h
```

## 4. Versions — how the numbering works

Format: **`MAJOR.MINOR.PATCH`**, plus **`-beta.N`** while not yet verified on
hardware. Example: `1.0.0-beta.2` = second test build of version 1.0.0.

| Part | Raise it when… | Effect on units in the field |
|---|---|---|
| **MAJOR** (1.x.x → 2.0.0) | the saved settings layout in EEPROM changes (also raise `FW_EEPROM_LAYOUT`) | unit reloads factory defaults → **must be recalibrated** |
| **MINOR** (1.0.x → 1.1.0) | a new feature or a new sensor profile is added | settings and calibration kept |
| **PATCH** (1.0.0 → 1.0.1) | a bug is fixed, nothing new | settings and calibration kept |
| **-beta.N** | each test build before hardware sign-off | — |

**Where the version appears**

| Where | Shows |
|---|---|
| Boot "SYSTEM CHECK" screen | `M30-EC v1.0.0-b2 PROD` |
| Info screen | `FW: v1.0.0-b2 PROD` |
| Serial / Bluetooth at power-up | `M30-EC v1.0.0-beta.2 PROD EC_CH2O_50PPM board M30-01-REV K (2026-11-26)` |
| Folder and sketch name | `M30_EC_v1.0.0b2` |

**How to release a new version**

1. In `BuildConfig.h` section 4, change `FW_VERSION_MAJOR/MINOR/PATCH`,
   `FW_PRERELEASE` (`N` for beta.N, `0` for a release) and `FW_RELEASE_DATE`.
   Only for a MAJOR change also raise `FW_EEPROM_LAYOUT`.
2. Rename folder **and** sketch to match, with `git mv` so history follows,
   e.g. `M30_EC_v1.0.0b2` → `M30_EC_v1.0.0` (Arduino requires the `.ino`
   name to equal the folder name).
3. Add a section to **Change history** below.
4. For a release (no beta): tag the commit `m30-ec-vX.Y.Z`.

**Automatic protection in the unit:** the EEPROM stores the settings-layout
version and the sensor ID. If either differs from the flashed firmware (new
MAJOR version, or firmware built for another sensor), the unit reloads
defaults and shows `CAL?` instead of using wrong calibration numbers.

**History of the numbering:** `0.9.0` = CH2O-only build (folder
`M30_CH2O_VerK_20260602_beta`); `1.0.0-beta.1` = first multi-sensor build
(`M30_EC`); `1.0.0-beta.2` = current (`M30_EC_v1.0.0b2`).

## 5. Build modes (`BuildConfig.h` section 2)

| Mode | Use | Gas reading | Run screen |
|---|---|---|---|
| `BUILD_PROD` | units that ship | real sensor | normal, no mV |
| `BUILD_DEV` | bench testing without a sensor | simulated sensor (follows the cal screens, random gas events) | `<gas> SIM`, detector mV in footer |

DEV builds print a compile warning — never ship them. Any other
`BUILD_MODE` value (including the removed `BUILD_DEMO`) stops the build.

**DEV serial / Bluetooth commands:** `SIM AUTO` (automatic profile),
`SIM PPM <x>` (hold a concentration), `SIM NOGAS` / `SIM GAS` (operator forgot
/ applied span gas), `SIM FAULT` / `SIM OK` (dead sensor / back to normal),
`SIM STATUS`.

## 6. Supported sensors (`BuildConfig.h` section 1)

| ID | `SENSOR_PROFILE` | Gas | Range | OVER above | Decimals | ADC gain | Signal | Cal gas values |
|---|---|---|---|---|---|---|---|---|
| 1 | EC_C2H4_100PPM | C2H4 (Ethylene) | 0–100 ppm | 110 | 1 | GAIN_FOUR | rises | 10, 25, 50, 100 |
| 2 | EC_CH2O_5PPM | CH2O (Formaldehyde) | 0–5 ppm | 5.5 | 2 | GAIN_FOUR | rises | 0.5, 1, 2, 5 |
| 3 | EC_CH2O_50PPM | CH2O (Formaldehyde) | 0–50 ppm | 55 | 2 | GAIN_TWO | rises | 1, 5, 10, 25, 50 |
| 4 | EC_CH3SH_10PPM | CH3SH (Methyl Mercaptan) | 0–10 ppm | 11 | 2 | GAIN_EIGHT | rises | 0.5, 1, 5, 10 |
| 5 | EC_CO_300PPM | CO (Carbon Monoxide) | 0–300 ppm | 330 | 1 | GAIN_FOUR | rises | 10, 25, 50, 100 |
| 6 | EC_CO_1000PPM | CO (Carbon Monoxide) | 0–1000 ppm | 1100 | 1 | GAIN_TWO | rises | 25, 50, 100, 250, 500 |
| 7 | EC_CL2_20PPM | Cl2 (Chlorine) | 0–20 ppm | 22 | 1 | GAIN_FOUR | falls | 0.5, 1, 5, 10 |
| 8 | EC_ETO_100PPM | ETO (Ethylene Oxide) | 0–100 ppm | 110 | 1 | GAIN_FOUR | rises | 1, 5, 10, 50 |
| 9 | EC_H2S_50PPM | H2S (Hydrogen Sulfide) | 0–50 ppm | 55 | 1 | GAIN_FOUR | rises | 1, 2, 5, 10, 25 |
| 10 | EC_H2S_100PPM | H2S (Hydrogen Sulfide) | 0–100 ppm | 110 | 1 | GAIN_FOUR | rises | 5, 10, 25, 50, 100 |
| 11 | EC_H2S_2000PPM | H2S (Hydrogen Sulfide) | 0–2000 ppm | 1100 ⚠ | 1 | GAIN_TWO | rises | 50, 100, 500, 1000, 2000 |
| 12 | EC_HCN_100PPM | HCN (Hydrogen Cyanide) | 0–100 ppm | 110 | 1 | GAIN_FOUR | rises | 5, 10, 25, 50 |
| 13 | EC_HCL_10PPM | HCl (Hydrogen Chloride) | 0–10 ppm | 11 | 1 | GAIN_FOUR | unconfirmed | 1, 5, 10 |
| 14 | EC_HF_10PPM | HF (Hydrogen Fluoride) | 0–10 ppm | 11 | 1 | GAIN_FOUR | unconfirmed | 1, 3, 6, 10 |
| 15 | EC_LEL_50PCT | Combustible (LEL), pellistor | 0–50 %LEL | 55 | 2 | GAIN_TWO | unconfirmed | 25, 50 |
| 16 | EC_NH3_100PPM | NH3 (Ammonia) | 0–100 ppm | 110 | 1 | GAIN_FOUR | rises | 10, 25, 50, 100 |
| 17 | EC_NO2_20PPM | NO2 (Nitrogen Dioxide) | 0–20 ppm | 22 | 1 | GAIN_FOUR | falls | 1, 5, 10, 20 |
| 18 | EC_O2_30PCT | O2 (Oxygen) | 0–30 % | 33 | 2 | GAIN_TWO | unconfirmed | 20.9 (air) |
| 19 | EC_O3_10PPM | O3 (Ozone) | 0–10 ppm | 11 | 1 | GAIN_FOUR | falls | 0.5, 1, 5, 10 |
| 20 | EC_PH3_10PPM | PH3 (Phosphine) | 0–10 ppm | 11 | 2 | GAIN_EIGHT | rises | 0.5, 1, 5, 10 |
| 21 | EC_SO2_20PPM | SO2 (Sulfur Dioxide) | 0–20 ppm | 22 | 1 | GAIN_FOUR | rises | 1, 5, 10, 20 |

- **Signal** = which way the detector output moves when gas rises; used to
  reject a span that moves the wrong way. "Rises/falls" are set from the
  chemistry and still need confirming on this board.
- Nominal zero and sensitivity are **TBD for all 21** — fill them in the
  profile files to enable the sensitivity check (§7).
- O2 alarms: **High = 23.5 % (enrichment)**, **Low = 19.5 % (deficiency)**.
- ⚠ H2S 2000 ppm shows OVER above 1100 ppm (profile "display cap") — confirm.
- **Adding a sensor:** copy `inc/sensors/EC_TEMPLATE.h` and follow the
  checklist in it (new ID at the end of the list, never reuse IDs; raise MINOR).

## 7. Calibration — what the unit checks

`CAL FAILED` / `ZERO FAILED` show the reason underneath:

| Message | Meaning |
|---|---|
| `Check gas & sensor` | the reading barely changed — span gas not applied or too little |
| `Sensor fault` | detector reads 0 mV or is at the top of the ADC range (dead / unplugged / railed) |
| `Do Cal Zero first` | no zero calibration has ever been stored |
| `Wrong direction` | output moved opposite to the sensor's known direction |
| `Sensitivity too low / high` | outside 30–300 % of nominal (only once nominal is filled in) |
| `No cal gas value` | cal gas value is 0 |

Run screen: `CAL?` = not calibrated, `FAULT` = sensor/ADC fault (no gas
alarms), `OVER` = above range (still alarms).

## 8. Feature switches & rollback (`BuildConfig.h` section 3)

| Switch | 1 (default) | 0 (original behaviour) |
|---|---|---|
| `FEATURE_WIDE_CLICK_WINDOW` | DOWN/S/RIGHT accept 30–800 ms presses | 110–310 ms only |
| `FEATURE_HOLD_TO_SCROLL` | hold DOWN scrolls Hour/Minute (`HOLD_SCROLL_*` set the speed) | one step per press |
| `FEATURE_NEW_FOOTER_LABELS` | footer `SKIP · SAVE · ▼` | `MENU · SET · OPTION` |

## 9. Open issues / to do

- **Reboot loop after upload on a tester's setup (2026-12-02)** — settings
  differed from §2 (QIO / 80MHz / Huge APP). Waiting for a retest with the
  §2 settings; if it still loops, get a "Verbose" log.
1. **Verify on a real unit** (DEV first, then PROD), then release **1.0.0**
   and merge into `main`.
2. Confirm signal direction for **HCl, HF, O2, LEL** — until then O2 and LEL
   can accept a dead cell during calibration.
3. Fill nominal zero / sensitivity per sensor.
4. Confirm the H2S 2000 ppm OVER limit (1100 ppm).
5. PEL alarm compares the live reading, not an 8-hour TWA.
6. A missing sensor input floats (~305 mV) → shows `CAL?`, not `FAULT`
   (needs a hardware pull-down or a known clean-air window).
7. Other product builds (M30 VerG, 4in1, CO2 demo, M10, M12, M20, M40, M103)
   still have the old EEPROM-persistence and ADC-scaling bugs.

---

## Change history

### 1.0.0-beta.2 — 2026-11-26

- README §2 **Upload settings**: known-good Arduino IDE Tools settings
  (ESP32 package 1.0.3, DIO, 40MHz, No OTA 2MB/2MB) next to a failing
  setup, differences in bold.
- PCB named **M30-01-REV K** (was "VerK") in the firmware identity and
  this README.
- **DEMO build mode removed** (random-reading trade-show mode). Build modes
  are now PROD and DEV only; `BUILD_PROD`/`BUILD_DEV` are numbered from 1 so
  a leftover `BUILD_DEMO` or a typo stops the build instead of silently
  building PROD.
- `CHANGELOG.md` became the master manual + change log and was renamed
  `README.md` (GitHub shows it on the folder page).
- Every code file starts with a PID Analyzers banner: logo, file, one-line
  description, author (Jason Wang), copyright.
- Removed unused headers: `CalManager.h`, `Gas.h`, `WebServer.h`,
  `MQTTFlashPublisher.h`, `MQTTRealTimePublisher.h`, and `pins.h` (old
  button-pin macros that disagreed with the real pins in `Globals.cpp`).
- **All settings in one file next to the `.ino`:** `inc/Version.h` merged
  into `BuildConfig.h` (section 4, "Firmware version"), and `BuildConfig.h`
  moved from `inc/` to the sketch folder. No setting changed. Entries below
  this one still say `inc/BuildConfig.h` / `inc/Version.h` (where they were then).
- Folder and sketch now carry the version: `M30/M30_EC_v1.0.0b2/
  M30_EC_v1.0.0b2.ino` (was `M30/M30_EC/M30_EC.ino`). Branch renamed to
  `claude/m30-ec-v1.0.0`.
- Fixed `SleepTimer.h` `getSelectedInterval()`: it had no `return`, so it
  returned a garbage value. Nothing calls it today (its only use is commented
  out), so no behaviour changes; it is now safe to use.

### 1.0.0-beta.1 — 2026-11-26

Branch `claude/m30-ch2o-calibration-m8snoe` (no PR yet; `main` does not have
these changes). Compiled and tested on a PC only (see below), not yet on an
ESP32 or a unit. **First boot after flashing reloads defaults: recalibrate.**

#### One firmware for 21 sensors
- Renamed `M30_CH2O_VerK_20260602_beta` → **`M30_EC`** (`M30_EC.ino`); history
  kept. Non-M30 profiles removed (NDIR CO2 ×2, PID ×3, TCD H2, EC 4-in-1).
- **Choose the sensor with one line** in `inc/BuildConfig.h`:
  `#define SENSOR_PROFILE EC_CH2O_50PPM`. 21 profiles: C2H4 100, CH2O 5/50,
  CH3SH 10, CO 300/1000, Cl2 20, ETO 100, H2S 50/100/2000, HCN 100, HCl 10,
  HF 10, LEL 50 %, NH3 100, NO2 20, O2 30 %, O3 10, PH3 10, SO2 20. A wrong
  name stops the build and lists the valid ones.
- Each profile now also holds: signal direction, nominal zero (mV) and
  sensitivity (mV/ppm), alarm directions/titles, ambient value, demo range.
  **Nominal zero/sensitivity are `SENSOR_TBD` for all 21** — fill them from
  datasheets or a good bench calibration (Info screen Zero / Sens).
- Run screen uses each sensor's own decimals (CH2O now shows 0.01 ppm in PROD
  and DEV too). DEMO shows a range per sensor (CH2O 50: 0.00–0.30 ppm as
  before) and its "DEMO" tag moved to the footer ("CH3SH DEMO" did not fit).
- `EC_TEMPLATE.h` rewritten as a checklist for adding sensor no. 22+.

#### Version system
- `inc/Version.h`: **1.0.0-beta.1**. Boot `M30-EC v1.0.0-b1 PROD`, Info
  `FW: v1.0.0-b1 PROD`, serial/Bluetooth
  `M30-EC v1.0.0-beta.1 PROD EC_CH2O_50PPM board VerK (2026-11-26)`.
- Build mode names are now PROD / DEV / DEMO ("VerK" is the board revision).
- EEPROM stores the settings-layout version and the sensor profile ID: a
  layout change or a firmware built for a different sensor reloads defaults
  (CAL?) instead of applying another sensor's calibration. Units from before
  1.0.0 reseed once.

#### Safety
- **O2 alarms fixed.** Both O2 alarm lists alarmed only when the reading went
  above the setpoint, so 19.5 % alarmed constantly in normal air and never on
  low oxygen. Now "Alarm : High" = 23.5 % enrichment (above),
  "Alarm : Low" = 19.5 % deficiency (below).
- **A dead/disconnected sensor no longer passes calibration** (it used to
  pass with a reversed slope and then read 0.0 with no alarms). Span and zero
  are rejected when the detector is faulted; span is rejected when the output
  moves the wrong way (sensors with known direction) or, once nominal values
  are filled in, when sensitivity is < 30 % or > 300 % of nominal. Still
  possible on **O2 and LEL** until their direction is confirmed (see below).
- Span is measured against the **stored zero**; skipping Cal Zero used to
  compare the span against 0 V. A span with no zero ever stored is refused.
- CAL FAILED / ZERO FAILED now say why: `Check gas & sensor`, `Sensor fault`,
  `Wrong direction`, `Do Cal Zero first`, `Sensitivity too low/high`.

#### DEV mode
- Simulator follows each profile (direction, range, O2 at 20.9 % with
  low-oxygen dips). New serial commands `SIM NOGAS` / `SIM GAS` (operator
  forgot the span gas → expect CAL FAILED, Check gas & sensor).

#### How it was checked (on a PC, not on the unit)
- `M30_EC.ino` and `MenuRenderer.cpp` compile for all 21 sensors × 3 modes
  (63 builds) against stand-in hardware libraries.
- Per sensor in DEV: zero → span passes and a held concentration reads back
  within 1–3 %; no-gas span fails "Check gas & sensor"; dead cell fails
  "Sensor fault" (except O2, LEL); wrong-way span fails; no alarm in clean
  air; O2 low alarm trips below 19.5 %. DEMO values stay in range at the
  display resolution.
- Every header, tag and title measured with the display font (all fit).

#### Known open issues (as of 1.0.0-beta.1 — current list at the top)
- **Signal direction not confirmed on this board** for HCl, HF, O2, LEL (set
  to 0 = no check); the 17 others are set from chemistry and marked "verify".
  If a correct span shows "Wrong direction", flip that profile's
  `SENSOR_SIGNAL_POLARITY`.
- **O2 and LEL can still accept a dead cell** (0 mV is allowed for them and
  direction is unknown). Confirm their direction / zero offset to close this.
- Nominal sensitivity is TBD everywhere: sensitivity check and realistic
  per-sensor DEV simulation are off until filled in.
- H2S 2000 ppm: over-range (display cap) is 1100 ppm, below its 2000 ppm full
  scale — readings above 1100 show OVER. Unchanged; confirm it is intended.
- ~~`SleepTimer.h`: `getSelectedInterval()` has no `return`.~~ Fixed in beta.2.
- Still open from 0.9.0: PEL is not an 8-hour TWA; missing-sensor input floats
  (~305 mV → CAL?, not FAULT); whole-mV resolution; other product builds
  still have the June EEPROM/ADC bugs.

#### Next steps (as of 1.0.0-beta.1)
1. Flash in **DEV** for one sensor; run Zero → Span → `SIM PPM`, `SIM NOGAS`,
   `SIM FAULT`; power-cycle; then flash with a *different* `SENSOR_PROFILE`
   and confirm it shows CAL?.
2. With real sensors: confirm direction (and fill nominal zero / sensitivity)
   per profile, starting with the ones you will ship.
3. When verified on hardware: set `FW_PRERELEASE 0` → **1.0.0**, tag
   `m30-ec-v1.0.0`, open the PR into `main`.

---

### 0.9.0 — 2026-11-26 (CH2O-only build)

Then folder `M30_CH2O_VerK_20260602_beta`.

#### Safety fixes
- **Alarm setpoints below 1 ppm work again.** High alarm 0.75 ppm and all PEL
  options (0.1 / 0.75 ppm) were rounded to 0 = OFF, so those alarms could never
  trigger. The cal-gas value had the same rounding (0.5 ppm → 0 on other
  profiles). `be37e13`
- **Saved hour/minute are range-checked**, so a brand-new board no longer reads
  past the end of the hour/minute tables. `aa84038`

#### Display
- Main reading shows **FAULT** (sensor reads 0 mV or ADC maxed out), **CAL?**
  (not calibrated) or **OVER** (above range) instead of `xxx`. FAULT and CAL?
  do not trigger gas alarms; OVER does. `5f61d92`
- Calibration wording: `DOWN: Start Cal` / `UP: Exit`,
  `Wait for stable, press S`. After the span step the unit shows
  **CAL PASSED**, or **CAL FAILED** + "Check gas & sensor" (it used to say
  CAL COMPLETE even on failure). `80b4612`
- Boot check typo `ADC1115` → `ADS1115`. `80b4612`
- Settings footer `MENU · SET · OPTION` → **SKIP · SAVE · ▼**; Bump Test shows
  **SKIP · TEST**. `bcfe6e9`
- Info screen fits the display (version line was clipped) and shows
  **Zero (mV)** and **Sens (mV/ppm)** instead of Int/Slp. Boot screen version
  line fixed too. `c11b585`

#### Buttons
- **Hold DOWN to scroll** on the Hour / Minute screens: 4 steps/s, then
  8 steps/s after 2.5 s held (hour lap ~4.4 s, 0→59 minutes ~8.9 s). Releasing
  adds no extra step; the value is still saved only with S. Speed is tunable
  via `HOLD_SCROLL_*` in `inc/BuildConfig.h`. `a9dd3cb`, slowed in `47d9a03`
- DOWN / S / RIGHT accept any 30–800 ms press (was 110–310 ms; quick taps were
  ignored). The ON (power) button is unchanged. `154190e`
- **Any key (DOWN / S / RIGHT) exits the Info page.** `c11b585`

#### Build modes — `inc/BuildConfig.h`
- One codebase, one line to switch: **PROD** (shipped), **DEV** (bench without
  a sensor: simulated sensor, raw mV on main screen, `SIM ...` serial
  commands), **DEMO** (random 0.00–0.30 ppm). The separate
  `demo_M30_CH2O_VerK_20260602` folder was removed (now DEMO mode). `c44bcc4`

#### Rolling back
| Change | Switch in `inc/BuildConfig.h` (set to `0`) | Or revert |
|---|---|---|
| Wider click window | `FEATURE_WIDE_CLICK_WINDOW` | `154190e` |
| Hold to scroll | `FEATURE_HOLD_TO_SCROLL` | `47d9a03`, then `a9dd3cb` |
| New footer labels | `FEATURE_NEW_FOOTER_LABELS` | `bcfe6e9` |

To restore the CH2O build exactly as it was before 0.9.0 (other products
untouched; it comes back under its old folder name):
`git checkout a473a0a -- M30/M30_CH2O_VerK_20260602_beta`

#### How it was checked (on a PC, not on the unit)
- Alarm/PEL/cal-value fix: the changed headers compiled with stand-in hardware
  libraries; 0.75 ppm and 0.1 ppm setpoints kept and trip correctly.
- FAULT / CAL? / OVER thresholds against the real CH2O profile and gain.
- DEV simulator: power-on → zero → span → 30 min field use, 50 random runs,
  all passed (cal passes, reading within 0.25 ppm + 3 %, alarms and OVER
  trigger, no false FAULT).
- Buttons: all four on/off switch combinations; scroll speed steady with a
  15–45 ms main loop; Run screen never repeats; ON button timing unchanged.
- Screen text widths measured with the display library's real font; Info
  screen rendered before/after (before matched the photo of the clipped line).

#### Known open issues (as of 0.9.0 — current list at the top)
- A dead/disconnected sensor can **pass span calibration** (voltage drops
  instead of rising); the unit then reads 0.0 and never alarms.
- DEV mode cannot yet simulate a failed calibration (no `SIM NOGAS`).
- "PEL" alarm compares the live reading, not an 8-hour TWA.
- With no sensor connected the input floats at ~305 mV, so a missing sensor
  shows CAL?, not FAULT. Needs a hardware pull-down or a known clean-air range.
- Readings use whole millivolts (~0.04 ppm per mV on this profile), so a low
  span (e.g. 5 ppm) can carry 1–2 % gain error.
- The other builds (M10, M12, M20, other M30s, M40, M103) still have the
  EEPROM-persistence and ADC-scaling bugs fixed in June for this build.

#### Next steps (as of 0.9.0)
1. Flash the final branch in **DEV** mode; run zero → span → `SIM PPM 5`
   (expect ~5.0), alarm at 0.75 ppm, `SIM PPM 60` (OVER), `SIM FAULT`;
   power-cycle and confirm the calibration stays.
2. Try hold-to-scroll and quick taps; if one press ever steps twice, raise the
   30 ms minimum or set `FEATURE_WIDE_CLICK_WINDOW` to 0.
3. Flash **PROD** and confirm the Run screen hides the mV and the Info screen
   fits.
4. Decide: fix the dead-sensor span pass + add `SIM NOGAS`; PEL rename or
   real TWA; remaining wording (`ZERO SET`, `RECALIBRATE`, alarm menu titles,
   `TIMER SLEEP`, `Set User ID`, `Alarm OFF` / `LOG-A`).
5. Open a PR into `main` once it is verified on the unit.
