# Phon Wire Protocol (v1)

>[!WARNING]
> Protocol contracts won't be pinned until 1.0.0 release. It may be changed anytime.

Phon headphones talk to host apps over BLE GATT using small binary frames (`"PH"` v1). Alongside GATT control, the protocol defines the `.phonota` update container, dual-bank flash headers, crash records, and a compact BLE advertising beacon.

Exact C/C++ types and bitmasks live in [`include/phon/proto/`](../include/phon/proto/protocol.h). Everything multi-byte on the wire is little-endian (`u16`, `u32`, `u64`, IEEE-754 `f32`), with one exception: the NIST P-256 signature (`r || s`) in `.phonota` is big-endian.

Watch out for the two CRC-16 variants:
- GATT frames use **CRC-16/CCITT-FALSE** (`poly=0x1021`, `init=0xFFFF`).
- Flash and OTA structures (`.phonota`, `h1000`, `PHTB`, crash dumps) use **CRC-16/XMODEM** (`poly=0x1021`, `init=0x0000`) to stay compatible with the JieLi ROM bootloader.

## BLE GATT layout

By default, headphones advertise as `Phon-S40` (Classic) and `Phon-S40 LE` (BLE). Custom names set through `0x06` are capped at 28 UTF-8 bytes so `"<name> LE"` always fits inside 31 bytes.

Custom UUIDs share the base `50484F4E-5334-3000-XXXX-000000000000` (ASCII `"PHONS40\0"`). In a 16-byte little-endian GATT table (`PHON_UUID128_LE(u16)`), that expands to:

```text
00 00 00 00 00 00 <lo> <hi> 00 30 34 53 4E 4F 48 50
```

| Characteristic | Short ID | UUID | Properties | Role |
| :--- | :---: | :--- | :--- | :--- |
| Service | `0x0001` | `50484F4E-5334-3000-0001-000000000000` | Primary Service | Phon control service |
| `CMD_RSP` | `0x0002` | `50484F4E-5334-3000-0002-000000000000` | `Read \| Write \| Notify` | Framed requests (write) and replies (notify) |
| `TELEM` | `0x0003` | `50484F4E-5334-3000-0003-000000000000` | `Read \| Notify` | Unsolicited `0x7F` events |
| `OTA_DATA` | `0x0004` | `50484F4E-5334-3000-0004-000000000000` | `WriteWithoutResponse \| Write` | Raw bulk OTA payload stream |

Standard Bluetooth SIG services exposed alongside it: Device Information (`0x180A`), Battery (`0x180F` / `0x2A19`), ASCS (`0x184E`), BASS (`0x184F`), and PACS (`0x1850`).

Negotiated link targets: ATT MTU `517` (max ATT value `512 B`), LE DLE `251 B` / `2120 us`, OTA flow-control window `4096 B`, raw OTA chunk `508 B`.

## Packet framing

Every command, response, and event fits in a single ATT packet (`<= 512 B`): 7 bytes of header, `0..503` bytes of payload, and a 2-byte trailing CRC.

```text
 0      1      2       3      4       5..6     7 .. 7+N-1    7+N .. 8+N
+------+------+-------+------+-------+--------+-------------+-----------+
| 0x50 | 0x48 | 0x01  | seq  | op    | len    | payload[N]  | crc16_le  |
| 'P'  | 'H'  | ver   | u8   | u8    | u16_le | 0..503 B    | CCITT     |
+------+------+-------+------+-------+--------+-------------+-----------+
```

- **Request**: written to `CMD_RSP`. `seq` is chosen by the host (`0..255`) and echoed back in the matching reply.
- **Response**: notified on `CMD_RSP` with `op = req_op | 0x80` and the same `seq`. `payload[0]` is always the status code (`phon_gatt_status_t`); any response data starts at `payload[1]`.
- **Event**: notified on `TELEM` with `op = 0x7F` and its own rolling `seq`. `payload[0]` is the event ID (`phon_gatt_event_id_t`).
- **CRC**: `CRC-16/CCITT-FALSE` over `frame[0 .. 7+N-1]`, appended little-endian.

Example (`SET_ANC_MODE` `0x02` — ANC On, Deep, wind off):

```text
Request:
  50 48  01  02  02  03 00  01 03 00     52 51
  └"PH"┘ v1 seq  op   len   mode/dep/wnd crc16 (0x5152)

Response:
  50 48  01  02  82  04 00  00 01 03 00  EB 36
  └"PH"┘ v1 seq  op   len   OK + echo    crc16 (0x36EB)
```

Status codes (`payload[0]` in responses):

- `0x00` `OK` — completed
- `0x01` `ERR_BAD_MAGIC` — first two bytes are not `"PH"`
- `0x02` `ERR_BAD_VERSION` — version byte is not `0x01`
- `0x03` `ERR_BAD_CRC` — CRC mismatch
- `0x04` `ERR_BAD_LEN` — truncated frame or `len > 503`
- `0x05` `ERR_UNKNOWN_OP` — unsupported opcode
- `0x06` `ERR_INVALID_ARG` — bad argument, range, or confirmation token
- `0x07` `ERR_STATE` — valid command, wrong device or OTA state
- `0x08` `ERR_HW_FAIL` — flash, radio, or peripheral failure
- `0x09` `ERR_BUF_TOO_SMALL` — response buffer overflow
- `0x0A` `PENDING` — accepted and running in background; poll again

## Commands

Payload layouts below describe the data *after* the `status` byte in responses.

### Core and device info

- **`0x01` `GET_DEVICE_STATE`** (`0 B` req -> `24 B` `phon_device_state_snapshot_t`):
  Returns a snapshot of the whole headset:
  `fw_ver` (`major`, `minor`, `patch` — `3 B`), `active_bank` (`1` or `2`), `battery_pct` (`0..100`), `battery_mv:u16`, `charging_flags` (`bit0` charging, `bit1` VBUS present, `bit2` full latched, `bit3` unread crash dump, `bit4` silent crash boot), `audio_mode` (`0` LDAC, `1` AAC/SBC, `2` LE Unicast, `3` Auracast), `active_codec` (`0..7`), `sample_rate_hz:u32`, `anc_mode` (`0..3`), `anc_depth` (`1..3`), `wind_noise_cancel` (`0|1`), `sleep_tier` (`0..3`), `imu_status`, `auracast_state` (`0..4`), `auracast_broadcast_id:u32`.
- **`0x02` `SET_ANC_MODE`** (`3 B` -> `3 B`):
  `[mode (0=off, 1=on, 2=transparency, 3=adaptive), depth (1=mild, 2=moderate, 3=deep), wind_cancel (0|1)]`. Echoes the 3 bytes and pushes `ANC_MODE_CHANGED` (`0x03`) and `SMART_ANC_STATE` (`0x08`) notifications.
- **`0x03` `SET_AUDIO_MODE`** (`1 B` -> `5 B`):
  Request is `phon_bt_audio_mode_t` (`0..3`). Replies with `[active_mode:u8, sample_rate_hz:u32]`.
- **`0x04` `AURACAST_CONTROL`**:
  First byte is action: `0x00` stop, `0x01` start scan, `0x02` stop scan, `0x03` join (`[0x03, broadcast_id:u32, encrypted:u8]` or `+ code[16]`), `0x04` list sources. Actions `0x00..0x03` return `[state:u8, broadcast_id:u32]`; `0x04` returns `[count:u8]` followed by `count` entries of `32 B` (`phon_auracast_source_entry_t`: `broadcast_id:u32`, `rssi_dbm:i8`, `encrypted:u8`, `broadcast_name[26]`).
- **`0x05` `GET_CAPABILITIES`** (`0 B` -> `16 B` `phon_capabilities_wire_t`):
  `[model_id:u16 (18 = S40), hw_rev:u8, max_peq_bands:u8 (64), factory_peq_bands:u8 (10), anc_depth_levels:u8 (3), supported_codecs_mask:u8, reserved:u8, feature_flags:u64]`. Clients should gate optional UI on `feature_flags` bits (`PHON_CAP_FEAT_*` in [`gatt_wire.h`](../include/phon/proto/gatt_wire.h)).
- **`0x06` `DEVICE_NAME`** (`0 B` GET or `1..28 B` UTF-8 SET -> active UTF-8 name):
  Leading/trailing ASCII whitespace is trimmed; control characters (`< 0x20` or `0x7F`) are rejected. Persists to flash and updates Classic, GAP, and LE Audio names.
- **`0x07` `GET_BUILD_INFO`** (`0 B` -> `10 B` + 2 length-prefixed UTF-8 strings):
  `[major:u8, minor:u8, patch:u8, build_flags:u8 (bit0=release, bit1=dirty), active_bank:u8, bank_flags:u8 (bit0=bank1_valid, bit1=bank2_valid), bank1_seq:u16, bank2_seq:u16, ver_len:u8, ver_str[ver_len], model_len:u8, model_str[model_len]]`. On release builds `ver_str` is the tag (`0.1.3`); on dev builds it is the short git hash.
- **`0x08` `PNP_ID_CFG`** (`0 B` GET or `8 B` SET -> `8 B` `PHON_PNP_CFG_WIRE_BYTES`, gated by `PHON_CAP_FEAT_PNP_SPOOF` bit 38):
  `[enabled:u8 (0|1), vendor_id_source:u8 (1=BT SIG, 2=USB-IF), vendor_id:u16, product_id:u16, version:u16]`. Optional Bluetooth Device ID (`0x1200`) / LE Audio DIS (`0x2A50`) spoofing (OFF by default); persists to flash and requires host re-pair to flush cached SDP/DIS records.

### Audio DSP

- **`0x10` `PEQ_SET_PREAMP`** (`8 B` -> `0 B`):
  `[left_db:f32, right_db:f32]`, both finite floats in `-36.0 .. +18.0 dB`.
- **`0x11` `PEQ_SET_BANDS_BATCH`** (`1 + 16*N B` -> `1 B` count):
  Uploads `1..31` bands in one frame (`[count:u8, band[count]]`). Each `16 B` band is:
  `[band_idx (0..63), ch_mask (1=L, 2=R, 3=Both), flags (bit0=enabled; bits[5:4]=layer tag in studio mode), biquad_type (0..7), freq_hz:f32 (5..48000), q:f32 (0.02..40), gain_db:f32 (-40..+40)]`.
- **`0x12` `PEQ_COMMIT`** (`0 B` or `4 B` -> `4 B`):
  Applies staged bands to hardware EQ. Optional `sample_rate_hz:u32` (`8000..192000`; `0` or omitted uses the active audio rate). Replies with `[applied_rate_hz:u32]`.
- **`0x13` `PEQ_DRIVER_COMP_TOGGLE`** (`1 B` -> `1 B`):
  Enables (`1`) or disables (`0`) the factory driver compensation curve and persists the toggle.
- **`0x14` `PEQ_STUDIO_CMD`**:
  Live-editing PEQ interface (`0x00` get state, `0x01` live delta apply of up to `30` bands without flash wear, `0x02` save to flash, `0x03` revert to saved, `0x04` reset flat, `0x05` read bands in pages of up to `28`). Supports layer tags (`legacy`, `user`, `autoeq`, `emulation`) and solo modes (`off`, `bandpass`, `isolate`).
- **`0x15` `PSYCHO_CFG`** (`20 B`):
  Fletcher-Munson loudness (`0xFF` volume follows A2DP), BS2B crossfeed preset (`0..4`) and M/S stereo width, tube warmth, psycho-bass, and headroom/clip protection flags.
- **`0x16` `CONVOLVER_CMD`**:
  `0x00` status, `0x01` params, `0x02` upload begin (`0x00` `PCM16_LE` or `0x01` `WAV/IRS`), `0x03` chunk (`<= 480 B`), `0x04` commit, `0x05` clear IR.

### Peripherals, Smart ANC, and ecosystem

- **`0x20` `SLEEP_AND_GESTURE_CFG`**:
  `6 B` legacy or `16 B` extended configuration covering sleep timers, IMU gestures/wear detection, touch/palm transparency, and dual-LED mode/colors.
- **`0x21` / `0x22` `SMART_ANC_SET_CFG` / `SMART_ANC_GET_CFG`**:
  Read/write `24 B` `phon_smart_anc_cfg_wire_t` (quiet room mode & manual FF/FB Q14 gains, wind/hood modes & sensitivity, anti-shock DRC, hum notch tracker, transparency profile/gain, speak-to-chat).
- **`0x23` `SMART_ANC_GET_TELEM`**:
  Returns `24 B` `phon_smart_anc_telem_wire_t` (effective FF/FB Q14 gains, ambient LF/HF dB, wind/hood %, detected hum Hz & prominence, active state flags, L/R seal %, leak dB, fit compensation dB, DMA frame counter).
- **`0x24` `FIT_CALIB_CMD`** (`4 B` -> `12 B`):
  `phon_fit_calib_cmd_wire_t` (`0` status, `1` capture reference, `2` run fit check, `3` set compensation config, `4` reset reference) returning `phon_fit_calib_rsp_wire_t`.
- **`0x25` `MULTIPOINT_CMD`**:
  `0x00` get state, `0x01` set config (policy: `0` call priority, `1` last active, `2` manual lock), `0x02` switch active host, `0x03` disconnect host. Reports up to 2 host slots (`36 B` each).
- **`0x26` `PAIRING_PROTO_CMD`**:
  `0x00` get config, `0x01` set config (`40 B` Google Fast Pair / Microsoft Swift Pair settings), `0x02` load `32 B` Fast Pair anti-spoofing key.
- **`0x27` `FIND_MY_CMD`**:
  `0x00` get state (`16 B`), `0x01` siren on/off, `0x02` offline beacon config (Apple / Google networks), `0x03` load beacon key.

### OTA, recovery, and diagnostics

- **`0x30` `OTA_BEGIN`**:
  Starts or polls an OTA session (see the OTA flow below). Sending a 1-byte `{0xAB}` payload aborts any active session.
  Manifest payload:
  - Unsigned (`39 B`): `[image_size:u32, ecrc:u16, flags:u8 (0x00), sha256[32]]`
  - Signed (`103 B`): `[image_size:u32, ecrc:u16, flags:u8 (0x01), sha256[32], ecdsa_sig[64]]`
- **`0x31` `OTA_DATA`**:
  Framed fallback when `OTA_DATA` (`0x0004`) cannot be used: `[offset:u32, data[1..499]]` -> `[new_offset:u32]` (returns `0x0A PENDING` if the flash write queue is busy).
- **`0x32` `OTA_FINALIZE`** (`0 B`):
  Triggers readback verification (CRC, SHA-256, P-256 signature), writes `h1000` on the inactive bank, and arms the tentative boot guard. Returns `0x0A PENDING` while running; polling `0x32` returns `[total_bytes:u32]` once done.
- **`0x33` `OTA_ROLLBACK`** (`4 B`):
  Requires confirmation token `"RBK!"` (`0x214B4252` LE). Invalidates the active bank's `h1000` so the next boot falls back to the other bank.
- **`0x34` `REBOOT_MASKROM_DFU`** (`4 B`):
  Requires `"DFU!"` (`0x21554644` LE). Reboots directly into MaskROM USB DFU.
- **`0x35` `READ_CRASH_DUMP`**:
  `0 B` reads stored `128 B` crash record(s). With a 1-byte payload: `0x01` erases the crash sector, `0x02` marks unread dumps as read.
- **`0x36` `HW1_DIAG_PROBE`**:
  Hardware bring-up probe: `0x00` get result, `0x01` start probe, `0x02` power snapshot.
- **`0x37` `SWITCH_BANK`** (`5 B`):
  `[target_bank (1|2), "BNK!" (0x214B4E42 LE)]`. Non-destructive bank switch: validates the target bank, promotes its `h1000.seq` to `active_seq + 1` without touching the currently running bank, flushes KV, and reboots.
- **`0x38` `READ_DEVICE_LOGS`** (`0 B` or `4 B`):
  Reads the timestamped runtime log ring. Request is empty (`offset=0, max_bytes=256`) or `[offset:u16, max_bytes:u16]`. Replies with `[total_bytes:u16, slice_len:u16, data[slice_len]]` (`slice_len <= 498`).

### Audio cues

- **`0x42` / `0x43` `SET_CUE_CONFIG` / `GET_CUE_CONFIG`**:
  Read/write `6 B` `phon_cue_config_wire_t`: `[enabled:u8, volume_pct:u8, enabled_mask:u32]`.

### Unsolicited events (`0x7F` on `TELEM`)

Events arrive as normal `"PH"` frames with `opcode = 0x7F` and `payload[0]` set to one of:

`0x01` `GESTURE_DETECTED` · `0x02` `BATTERY_CHANGED` · `0x03` `ANC_MODE_CHANGED` · `0x04` `AUDIO_MODE_CHANGED` · `0x05` `AURACAST_STATE` · `0x06` `SLEEP_TIER_CHANGED` · `0x07` `OTA_WINDOW_ACK` · `0x08` `SMART_ANC_STATE` · `0x09` `MULTIPOINT_CHANGED`.

## OTA flow and `.phonota` container

Flash erase and signature verification happen on the headset's main task (`app_core`), not inside the BLE callback, so both `OTA_BEGIN` and `OTA_FINALIZE` are asynchronous:

1. Host parses the `128 B` `.phonota` header and sends the `103 B` signed manifest via `OTA_BEGIN` (`0x30`). Headset replies `0x0A PENDING` while erasing the inactive bank.
2. Host polls `OTA_BEGIN` with a `0 B` payload until status is `0x00 OK`, receiving `[window_bytes:u16 (4096), max_chunk:u16 (508)]`.
3. Host streams ciphertext chunks (`<= 508 B`) via `WriteWithoutResponse` to `OTA_DATA` (`0x0004`), pausing after every `window_bytes` until `OTA_WINDOW_ACK` (`0x07`) arrives on `TELEM`.
4. After the last byte is acked, host sends `OTA_FINALIZE` (`0x32`, `0 B`). Headset replies `0x0A PENDING` while hashing the written flash bank and checking the P-256 signature.
5. Host polls `OTA_FINALIZE` (`0 B`) until `0x00 OK` (`[total_bytes:u32]`). Power-cycling boots the new bank under the 15-second tentative guard.

### `.phonota` header (`128 B` `phon_ota_hdr_t`)

Immediately followed by `image_size` bytes of flash-encrypted bank ciphertext (`<= 0x0F7000` bytes).

| Offset | Size | Type | Field | Notes |
| :---: | :---: | :--- | :--- | :--- |
| `+0x00` | `8 B` | `u8[8]` | `magic` | `"PHONOTA\x01"` (`50 48 4F 4E 4F 54 41 01`) |
| `+0x08` | `8 B` | `u8[8]` | `hw_id` | Target SoC ID (JL708N: `0x00004A4C3730384E` LE) |
| `+0x10` | `4 B` | `u32` | `fw_ver` | `(major << 16) \| (minor << 8) \| patch` |
| `+0x14` | `4 B` | `u32` | `image_size` | Ciphertext length (`1 .. 0x0F7000`) |
| `+0x18` | `2 B` | `u16` | `ecrc` | `CRC-16/XMODEM` over ciphertext payload |
| `+0x1A` | `2 B` | `u16` | `ed` | `CRC-16/XMODEM` over decrypted plaintext bank |
| `+0x1C` | `2 B` | `u16` | `chip_key` | Flash sector cipher key (default `0x3496`) |
| `+0x1E` | `2 B` | `u16` | `hdr_crc16` | `CRC-16/XMODEM` over header bytes `[0x00..0x1D]` (`30 B`) |
| `+0x20` | `32 B` | `u8[32]` | `sha256` | SHA-256 digest of ciphertext payload |
| `+0x40` | `64 B` | `u8[64]` | `ecdsa_sig` | NIST P-256 raw `(r \|\| s)` big-endian over `sha256` |

### Dual-bank boot headers (`h1000` and `PHTB`)

Each firmware bank (Bank 1 at `0x00001000`, Bank 2 at `0x000FB000`) begins with a `32 B` `phon_h1000_hdr_t` encrypted with `jl_crypt(0xFFFF)`. On reset, the bootloader runs the valid bank with the higher `seq`:

| Offset | Size | Type | Field | Notes |
| :---: | :---: | :--- | :--- | :--- |
| `+0x00` | `2 B` | `u16` | `eh` | `CRC-16/XMODEM` over bytes `[0x02..0x1F]` |
| `+0x02` | `2 B` | `u16` | `ed` | Plaintext bank CRC |
| `+0x04` | `2 B` | `u16` | `ecrc` | Ciphertext bank CRC (`[bank+0x20 .. +el]`) |
| `+0x06` | `2 B` | `u16` | `seq` | Monotonic sequence number |
| `+0x08` | `4 B` | `u32` | `el` | Payload length (`<= 0x0F7000`) |
| `+0x0C` | `20 B` | `u8[20]` | `pad` | `0xFF` |

Because NOR flash allows programming `1 -> 0` bits in place without erasing a 4 KB sector (which would crash XIP code running from that bank), emergency rollback (`0x33` or `[ANC]+[Vol-]`) simply overwrites the active `h1000` with 32 zero bytes. Decrypted with `0xFFFF`, all-zeros yields `eh = 0xDFFF` against an expected CRC of `0xAC87`, so the bootloader skips that bank on reboot.

OTA updates also write a `32 B` `phon_tentative_meta_t` record at `0x1F3000`. Its `state_bits` byte only ever clears bits (`0xFF` armed -> `0xFE` booting -> `0x00` confirmed, or `0xF0` rolled back). If the new bank fails to confirm within `15000 ms`, the guard invalidates it and falls back to the previous bank:

| Offset | Size | Type | Field | Notes |
| :---: | :---: | :--- | :--- | :--- |
| `+0x00` | `4 B` | `u32` | `magic` | `0x50485442` (`"PHTB"`) |
| `+0x04` | `4 B` | `u32` | `target_bank_base` | `0x00001000` or `0x000FB000` |
| `+0x08` | `2 B` | `u16` | `target_seq` | Expected `h1000.seq` |
| `+0x0A` | `2 B` | `u16` | `header_crc16` | `CRC-16/XMODEM` over `[0x00..0x09]` (`10 B`) |
| `+0x0C` | `4 B` | `u32` | `timeout_ms` | Confirmation window (`15000`) |
| `+0x10` | `1 B` | `u8` | `state_bits` | `0xFF` / `0xFE` / `0x00` / `0xF0` |
| `+0x11` | `15 B` | `u8[15]` | `reserved` | `0xFF` |

## Crash dumps (`128 B` `phon_crash_record_t`)

CPU exceptions and watchdog resets append a `128 B` record into a dedicated 4 KB flash sector (`32` slots per sector before wrap/clear).

| Offset | Size | Type | Field | Notes |
| :---: | :---: | :--- | :--- | :--- |
| `+0x00` | `4 B` | `u32` | `magic` | `0x50484F4E` (`"PHON"`) |
| `+0x04` | `2 B` | `u16` | `version` | `1` |
| `+0x06` | `2 B` | `u16` | `crc16` | `CRC-16/XMODEM` over `[0x08..0x7F]` (`120 B`) |
| `+0x08` | `4 B` | `u32` | `active_bank_base` | `0x00001000` or `0x000FB000` |
| `+0x0C` | `4 B` | `u32` | `uptime_ms` | Milliseconds since boot |
| `+0x10` | `64 B` | `u32[16]` | `regs` | `R0..R15` |
| `+0x50` | `4 B` | `u32` | `reti` | Faulting PC (`RETI`) |
| `+0x54` | `4 B` | `u32` | `rets` | Return address (`RETS`) |
| `+0x58` | `4 B` | `u32` | `psr` | Processor status / `ICFG` |
| `+0x5C` | `36 B` | `char[36]` | `last_log` | NUL-terminated tail of recent log output |

## BLE manufacturer beacon (`13 B` `phon_beacon_ad_t`)

Advertised as Manufacturer Specific Data (`0xFF`) so apps can identify Phon devices, battery level, and tentative OTA state before connecting.

| Offset | Size | Type | Field | Value |
| :---: | :---: | :--- | :--- | :--- |
| `0` | `1 B` | `u8` | `ad_len` | `12` |
| `1` | `1 B` | `u8` | `ad_type` | `0xFF` |
| `2..3` | `2 B` | `u16` | `mfg_id` | `0x464F` (`4F 46` on the wire) |
| `4` | `1 B` | `u8` | `beacon_ver` | `1` |
| `5..6` | `2 B` | `u16` | `model_id` | `0x0040` (S40) |
| `7` | `1 B` | `u8` | `proto_ver` | `1` |
| `8` | `1 B` | `u8` | `flags` | `bit0` connectable, `bit1` tentative OTA, `bit2` charging, `bit3` dual battery |
| `9` | `1 B` | `u8` | `battery_pct` | `0..100`, or `0xFF` if unknown |
| `10..11` | `2 B` | `u16` | `feature_hint_lo16` | Low 16 bits of `feature_flags` |
| `12` | `1 B` | `u8` | `reserved` | `0x00` |
