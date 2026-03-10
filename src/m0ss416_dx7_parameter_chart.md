# M0SS-416 to DX7 Parameter Translation Chart

Derived from firmware mappings in `buttons.h/.cpp`, `uimenu.cpp`, and `rgb_led.cpp`.

## Global Section

| DX7 parameter | DX7 value range | M0SS-416 control | M0SS-416 value range |
|---|---:|---|---:|
| Pitch EG Rate 1 | 0-99 | `PITCH-EG 1` + `ALT` (RATE side) | 0-99 |
| Pitch EG Rate 2 | 0-99 | `PITCH-EG 2` + `ALT` (RATE side) | 0-99 |
| Pitch EG Rate 3 | 0-99 | `PITCH-EG 3` + `ALT` (RATE side) | 0-99 |
| Pitch EG Rate 4 | 0-99 | `PITCH-EG 4` + `ALT` (RATE side) | 0-99 |
| Pitch EG Level 1 | 0-99 | `PITCH-EG 1` (LVL side) | 0-99 |
| Pitch EG Level 2 | 0-99 | `PITCH-EG 2` (LVL side) | 0-99 |
| Pitch EG Level 3 | 0-99 | `PITCH-EG 3` (LVL side) | 0-99 |
| Pitch EG Level 4 | 0-99 | `PITCH-EG 4` (LVL side) | 0-99 |
| Algorithm | 1-32 (stored as 0-31) | `OP/ALGO` + `ALT` | 0-31 |
| Feedback | 0-7 | `FB` | 0-7 |
| Osc Key Sync | Off/On | `KEY.SYNC` (toggle) | 0/1 |
| LFO Speed | 0-99 | `FRQ` | 0-99 |
| LFO Delay | 0-99 | `DLY` + `ALT` | 0-99 |
| LFO PMD | 0-99 | `PMD` | 0-99 |
| LFO AMD | 0-99 | `AMD` + `ALT` | 0-99 |
| LFO Sync | Off/On | `SYNC` (toggle) | 0/1 |
| LFO Wave | Triangle, Saw Down, Saw Up, Square, Sine, S/H | `WAV` (cycles modes) | 0-5 |
| LFO Pitch Mod Sens | 0-7 | `PMS` + `ALT` | 0-7 |
| Transpose | C1-C5 (or -24..+24 semitones) | `TRANSPOSE` + `ALT` | 0-48 |

## Operator Section

| DX7 parameter | DX7 value range | M0SS-416 control | M0SS-416 value range |
|---|---:|---|---:|
| Operator Select | OP1-OP6 | `OP/ALGO` (non-ALT cycles OP) | 0-5 (OP1-OP6) |
| EG Rate 1 | 0-99 | `AMP.EG 1` + `ALT` (RATE side) | 0-99 |
| EG Rate 2 | 0-99 | `AMP.EG 2` + `ALT` (RATE side) | 0-99 |
| EG Rate 3 | 0-99 | `AMP.EG 3` + `ALT` (RATE side) | 0-99 |
| EG Rate 4 | 0-99 | `AMP.EG 4` + `ALT` (RATE side) | 0-99 |
| EG Level 1 | 0-99 | `AMP.EG 1` (LVL side) | 0-99 |
| EG Level 2 | 0-99 | `AMP.EG 2` (LVL side) | 0-99 |
| EG Level 3 | 0-99 | `AMP.EG 3` (LVL side) | 0-99 |
| EG Level 4 | 0-99 | `AMP.EG 4` (LVL side) | 0-99 |
| Break Point | Note name A-1..C8 | `BRK.P` | 0-99 |
| L Key Scale Depth | 0-99 | `DPTH.L` | 0-99 |
| R Key Scale Depth | 0-99 | `DPTH.R` + `ALT` | 0-99 |
| L Key Scale Curve | -LIN, -EXP, +EXP, +LIN | `L.CURVE` (cycles) | 0-3 |
| R Key Scale Curve | -LIN, -EXP, +EXP, +LIN | `R.CURVE` (cycles) | 0-3 |
| Rate Scaling | 0-7 | `R.SCALE` | 0-7 |
| Amp Mod Sens | 0-3 | `A.MOD` + `ALT` | 0-3 |
| Key Velocity Sens | 0-7 | `K.VEL` | 0-7 |
| Output Level | 0-99 | `LVL` + `ALT` | 0-99 |
| Oscillator Mode | Ratio/Fixed | `F.MODE` (toggle) | 0/1 |
| Freq Coarse (Ratio mode) | 0-31 (effective coarse ratio: 0->0.50, 1->1.00 ... 31->31.00) | `COARSE` (with `F.MODE=Ratio`) | 0-31 |
| Freq Coarse (Fixed mode) | 0-31 accepted by firmware; effective decade uses `value % 4`: 0/4/8/...->1, 1/5/9/...->10, 2/6/10/...->100, 3/7/11/...->1000 | `COARSE` (with `F.MODE=Fixed`) | 0-31 |
| Freq Fine | 0-99 | `FINE` + `ALT` | 0-99 |
| Osc Detune | -7..+7 | `TUNE` | 0-14 |
| Operator Enable | Off/On | (not on panel as dedicated button) | 0/1 |

## Conversion Notes (for DX7 Patch Sheets)

- `BRK.P` note conversion uses a direct index table:
  - 0 = `A-1`
  - 27 = `C2`
  - 28 = `C#2`
  - 39 = `C3`
  - 99 = `C8`
- `TUNE` is stored/displayed as `0..14`, where DX7 detune is:
  - `DX7 detune = M0SS value - 7`
  - Example: M0SS `7` => DX7 detune `0`, M0SS `14` => `+7`, M0SS `0` => `-7`
- `TRANSPOSE` uses `0..48` where:
  - 0 = `C1`
  - 24 = `C3`
  - 48 = `C5`
- `F.MODE` mapping:
  - 0 = `Ratio`
  - 1 = `Fixed`
- LFO wave index mapping in firmware is:
  - 0 `Triangle`, 1 `Saw Down`, 2 `Saw Up`, 3 `Square`, 4 `Sine`, 5 `Sample/Hold`

## Firmware Quirk To Be Aware Of

Current code toggles `KEY.SYNC` when pressing `SYNC` (instead of toggling `LFO SYNC`).
