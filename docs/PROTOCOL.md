# Phon Wire Protocol Specification (v1)

Authoritative C11 / C++20 headers: [`include/phon/proto/`](../include/phon/proto/protocol.h).

---

## 1. BLE GATT Service, UUIDs & Link Parameters

- **Device Names**: `Phon-S40` (Classic BR/EDR) / `Phon-S40 LE` (BLE)
- **128-bit UUID Base** (`"PHONS40\0"` ASCII prefix): `50484F4E-5334-3000-XXXX-000000000000`
  - Little-endian GATT table expansion: `PHON_UUID128_LE(u16)` = `00 00 00 00 00 00 <lo> <hi> 00 30 34 53 4E 4F 48 50`

| Role | UUID | Short ID | Properties |
| :--- | :--- | :---: | :--- |
| Primary Service | `50484F4E-5334-3000-0001-000000000000` | `0x0001` | GATT Primary Service |
| Command / Response (`CMD_RSP`) | `50484F4E-5334-3000-0002-000000000000` | `0x0002` | `Read \| Write \| Notify` |
| Telemetry / Events (`TELEM`) | `50484F4E-5334-3000-0003-000000000000` | `0x0003` | `Read \| Notify` |
| Fast OTA Stream (`OTA_DATA`) | `50484F4E-5334-3000-0004-000000000000` | `0x0004` | `WriteWithoutResponse \| Write` |

- **Target Link Parameters**: ATT MTU `517`, max ATT value `512 B`, DLE `251` octets / `2120 us`, OTA window `4096 B`, OTA raw chunk `508 B`.

---

## 2. `"PH"` v1 Binary Packet Envelope

Every framed command, response, and event fits in a single `<= 512 B` ATT operation (`7 B` header + `0..503 B` payload + `2 B` CRC):

| Offset | Size | Type | Field | Description |
| :---: | :---: | :--- | :--- | :--- |
| `0` | `1 B` | `u8` | `magic0` | `0x50` (`'P'`) |
| `1` | `1 B` | `u8` | `magic1` | `0x48` (`'H'`) |
| `2` | `1 B` | `u8` | `version` | `0x01` (`PHON_PROTO_VER`) |
| `3` | `1 B` | `u8` | `seq` | Request/response correlation byte (`0..255`); independent counter on `0x7F` events |
| `4` | `1 B` | `u8` | `opcode` | Request `0x01..0x43`, Response `req \| 0x80`, Unsolicited Event `0x7F` |
| `5..6` | `2 B` | `u16_le` | `len` | Payload length `N` (`0..503`) |
| `7..7+N-1` | `N B` | `u8[N]` | `payload` | Response `payload[0]` is `phon_gatt_status_t`; Event `payload[0]` is `phon_gatt_event_id_t` |
| `7+N..8+N` | `2 B` | `u16_le` | `crc16` | `CRC-16/CCITT-FALSE` (`poly=0x1021`, `init=0xFFFF`) over `frame[0 .. 7+N-1]` |

### Status Codes (`phon_gatt_status_t`)

- `0x00` `OK`, `0x01` `ERR_BAD_MAGIC`, `0x02` `ERR_BAD_VERSION`, `0x03` `ERR_BAD_CRC`, `0x04` `ERR_BAD_LEN`, `0x05` `ERR_UNKNOWN_OP`, `0x06` `ERR_INVALID_ARG`, `0x07` `ERR_STATE`, `0x08` `ERR_HW_FAIL`, `0x09` `ERR_BUF_TOO_SMALL`, `0x0A` `PENDING`.

### Opcodes (`phon_gatt_opcode_t`)

- **Core (`0x01..0x06`)**: `0x01` `GET_DEVICE_STATE` (`24 B` snapshot), `0x02` `SET_ANC_MODE`, `0x03` `SET_AUDIO_MODE`, `0x04` `AURACAST_CONTROL`, `0x05` `GET_CAPABILITIES` (`16 B`), `0x06` `DEVICE_NAME` (`0 B` = GET, `1..28 B` UTF-8 = SET; returns active UTF-8 name).
- **Audio DSP (`0x10..0x16`)**: `0x10` `PEQ_SET_PREAMP`, `0x11` `PEQ_SET_BANDS_BATCH` (`1..31` bands @ `16 B`), `0x12` `PEQ_COMMIT`, `0x13` `PEQ_DRIVER_COMP_TOGGLE`, `0x14` `PEQ_STUDIO_CMD`, `0x15` `PSYCHO_CFG` (`20 B`), `0x16` `CONVOLVER_CMD`.
- **Peripherals, Smart ANC & Ecosystem (`0x20..0x27`)**: `0x20` `SLEEP_AND_GESTURE_CFG` (`6 B` legacy / `16 B` ext), `0x21` `SMART_ANC_SET_CFG` (`24 B`), `0x22` `SMART_ANC_GET_CFG` (`24 B`), `0x23` `SMART_ANC_GET_TELEM` (`24 B`), `0x24` `FIT_CALIB_CMD` (`4 B` cmd / `12 B` rsp), `0x25` `MULTIPOINT_CMD`, `0x26` `PAIRING_PROTO_CMD`, `0x27` `FIND_MY_CMD`.
- **OTA & Diagnostics (`0x30..0x36`)**: `0x30` `OTA_BEGIN` (`39 B` unsigned / `103 B` signed; `{0xAB}` aborts), `0x31` `OTA_DATA` (framed fallback), `0x32` `OTA_FINALIZE`, `0x33` `OTA_ROLLBACK` (`"RBK!"`), `0x34` `REBOOT_MASKROM_DFU` (`"DFU!"`), `0x35` `READ_CRASH_DUMP`, `0x36` `HW1_DIAG_PROBE`.
- **Cues (`0x42..0x43`)**: `0x42` `SET_CUE_CONFIG` (`6 B`), `0x43` `GET_CUE_CONFIG` (`6 B`).

### Telemetry Event IDs (`0x7F` Notify on `...0003`)

`0x01` `GESTURE_DETECTED`, `0x02` `BATTERY_CHANGED`, `0x03` `ANC_MODE_CHANGED`, `0x04` `AUDIO_MODE_CHANGED`, `0x05` `AURACAST_STATE`, `0x06` `SLEEP_TIER_CHANGED`, `0x07` `OTA_WINDOW_ACK`, `0x08` `SMART_ANC_STATE`, `0x09` `MULTIPOINT_CHANGED`.

---

## 3. `.phonota` Container (`128 B` Header + Ciphertext)

All `.phonota` and flash-record CRCs use **`CRC-16/XMODEM`** (`poly=0x1021`, `init=0x0000`, little-endian).

| Offset | Size | Field | Description |
| :---: | :---: | :--- | :--- |
| `+0x00..0x07` | `8 B` | `magic` | `"PHONOTA\x01"` (`50 48 4F 4E 4F 54 41 01`) |
| `+0x08..0x0F` | `8 B` | `hw_id` | Target SoC ID (e.g., `0x00004A4C3730384E` LE) |
| `+0x10..0x13` | `4 B` | `fw_ver` | `(major << 16) \| (minor << 8) \| patch` |
| `+0x14..0x17` | `4 B` | `image_size` | Ciphertext byte count (`1 .. 0x0F7000`) |
| `+0x18..0x19` | `2 B` | `ecrc` | `CRC-16/XMODEM` of ciphertext payload |
| `+0x1A..0x1B` | `2 B` | `ed` | `CRC-16/XMODEM` of decrypted plaintext bank |
| `+0x1C..0x1D` | `2 B` | `chip_key` | Flash sector cipher key (default `0x3496`) |
| `+0x1E..0x1F` | `2 B` | `hdr_crc16` | `CRC-16/XMODEM` over bytes `[0x00..0x1D]` (`30 B`) |
| `+0x20..0x3F` | `32 B` | `sha256` | `SHA-256` digest of ciphertext payload |
| `+0x40..0x7F` | `64 B` | `ecdsa_sig` | NIST P-256 raw `(r \|\| s)` big-endian signature |

Dual-bank boot metadata uses `phon_h1000_hdr_t` (`32 B`) and `phon_tentative_meta_t` (`32 B`, magic `0x50485442` `"PHTB"`, `15000 ms` confirmation window).

---

## 4. Crash Dump (`128 B` `phon_crash_record_t`)

- `magic = 0x50484F4E` (`"PHON"`), `version = 1`, `crc16` = `CRC-16/XMODEM` over `[0x08..0x7F]` (`120 B`).
- Captures `active_bank_base`, `uptime_ms`, `regs[16]` (`R0..R15`), `reti`, `rets`, `psr`, and `last_log[36]`.

---

## 5. BLE Manufacturer Beacon (`13 B` `phon_beacon_ad_t`)

| Offset | Size | Field | Value |
| :---: | :---: | :--- | :--- |
| `0` | `1 B` | `ad_len` | `12` |
| `1` | `1 B` | `ad_type` | `0xFF` (Manufacturer Specific Data) |
| `2..3` | `2 B` | `mfg_id` | `0x464F` LE (`4F 46`) |
| `4` | `1 B` | `beacon_ver` | `1` |
| `5..6` | `2 B` | `model_id` | `0x0040` LE (S40) |
| `7` | `1 B` | `proto_ver` | `1` |
| `8` | `1 B` | `flags` | `bit0`: connectable, `bit1`: tentative OTA, `bit2`: charging, `bit3`: dual battery |
| `9` | `1 B` | `battery_pct` | `0..100` or `0xFF` (unknown) |
| `10..11` | `2 B` | `feature_hint_lo16` | Low 16 bits of `feature_flags` |
| `12` | `1 B` | `reserved` | `0x00` |
