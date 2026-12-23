# Meccanoid G15 BLE protocol

The client is the BLE central. The G15 is the peripheral. Codes and payload bytes below are hexadecimal; offsets and counts are decimal.

## Connect

1. Scan for `MECCANOID` devices. The emulator advertises as `MECCANOID A1B2C3`.
2. Discover service **FFF0**. Subscribe to **FFF1** notifications before writing to **FFF2**. Expand short UUIDs as `0000xxxx-0000-1000-8000-00805f9b34fb`.
3. Send **Handshake**. On a physical robot, press the yellow button if prompted. Wait for a valid `1A` reply. Payload prefix `00 01 FF` means rejection.
4. Send **Status**. A small G15 returns `02` at byte 1.

## Frame format

One write or notification carries **20 binary bytes**. Do not send hex text.

| Offset | Value |
|---|---|
| 0 | Command |
| 1–17 | Payload, right-padded with zeros unless specified |
| 18–19 | Sum of unsigned bytes 0–17, high byte first |

Check length and checksum before decoding. Read replies use the same command code. Send one request at a time; actions may not reply. Typical polling intervals: 500 ms for status, 100 ms for pose.

## Commands

| Code | Payload or reply |
|---|---|
| `01` | Read status. Reply offsets: 1 model, 2 and 4 firmware version, 3 language, 8 button mask, 12 raw battery code, 13 recording count, 14 preset count, 16 error. |
| `02` / `03` | Read channels 1–4 / 5–8. Four slots per channel: `00` empty, `01` servo, `02` LED. |
| `06` / `07` | Set / read name, up to 16 printable ASCII bytes. |
| `08` | Write all eight positions followed by nine `01` bytes. Requires direct mode on the emulator. |
| `09` / `0A` | Read pose (reply bytes 1–8) / servo modes (bytes 1–16). |
| `0B` | Set servo mode using the table below. |
| `0C` | Eight servo colors, eight `04` bytes, one `00`. Color bits: red 1, green 2, blue 4. |
| `0D` | Left direction, right direction, left speed, right speed, `FF FF`. Forward `01`, reverse `02`, speed 0–255. |
| `11` | Eyes: `00 00`, then `8 × green + red`, then blue. Each component ranges from 0 to 7. |
| `13`–`17` | Recording info, rename, play, record, delete. Slot in byte 1. Not emulated. |
| `18` | Read preset by ID. Reply: ID, duration code, up to 15 ASCII name bytes. |
| `19` | Play preset: ID, variant (default `00`). Wake uses seventeen `1D` bytes instead. The emulator tracks the ID without animating. |
| `1A` | Handshake: `01 00 01`. |
| `1B` / `1D` | Set / read clock. Four HHMM digits (12-hour), AM/PM flag (0/1), zero, month, day, four year digits. Numeric, not ASCII. |
| `1C` | Four chest LED flags (0/1): blue, red, green, yellow. Button masks in the same order: `01 02 04 08`. |
| `1F` / `20` | Set / read 16 mapping entries. High nibble = channel, low = slot, both zero-based. `FF` = unassigned. |

## Arm control

| Payload | v1 | v4 |
|---|---|---|
| Read pose `09` | 17 × `01` | 17 × `00` |
| Read mode `0B` | 17 × `01` | 16 × `04`, then `00` |
| Direct mode `0B` | 17 × `00` | 16 × `02`, then `00` |

The emulator accepts both variants. On hardware, confirm the firmware profile first. Support the arms before selecting read mode, which may release torque.

Read `09`, keep all eight positions, select direct mode with `0B`, then write `08`. **Frame bytes 2–5** are the right elbow, right shoulder, left shoulder and left elbow, from the robot’s perspective. Change one joint in small steps. Values are raw positions, not degrees. Avoid interleaving pose reads with writes because reads may change the mode.

On a real robot, explicitly stop the wheels before disconnecting. A wheel stop may not cancel a running preset.

## Test frames

Write one row at a time to FFF2, excluding the label.

```text
Handshake     1A 01 00 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 1C
Status        01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01
Blue eyes     11 00 00 00 07 00 00 00 00 00 00 00 00 00 00 00 00 00 00 18
Eyes off      11 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 11
Stop wheels   0D 00 00 00 00 FF FF 00 00 00 00 00 00 00 00 00 00 00 02 0B
```
