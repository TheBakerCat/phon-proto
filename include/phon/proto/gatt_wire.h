/*
 * Phon Wire Protocol — BLE GATT v1 Wire Specification
 * Pure C11 / C++20 header (zero firmware-internal dependencies).
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PHON_PROTO_GATT_WIRE_H
#define PHON_PROTO_GATT_WIRE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "phon/proto/smart_anc_wire.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Standard Bluetooth SIG 16-bit Service & Characteristic UUIDs */
#define PHON_BLE_UUID_SVC_DEVICE_INFO       0x180AU
#define PHON_BLE_UUID_SVC_BATTERY           0x180FU
#define PHON_BLE_UUID_SVC_BASS              0x184FU
#define PHON_BLE_UUID_SVC_ASCS              0x184EU
#define PHON_BLE_UUID_SVC_PACS              0x1850U
#define PHON_BLE_UUID_CHAR_BATTERY_LEVEL    0x2A19U

/* Custom Phon S40 128-bit UUIDs ("PHONS40\0" ASCII prefix) */
#define PHON_GATT_SVC_SHORT_ID              0x0001U
#define PHON_GATT_CMD_SHORT_ID              0x0002U
#define PHON_GATT_TELEM_SHORT_ID            0x0003U
#define PHON_GATT_OTA_SHORT_ID              0x0004U

#define PHON_GATT_SVC_UUID_STR              "50484F4E-5334-3000-0001-000000000000"
#define PHON_GATT_CMD_UUID_STR              "50484F4E-5334-3000-0002-000000000000"
#define PHON_GATT_TELEM_UUID_STR            "50484F4E-5334-3000-0003-000000000000"
#define PHON_GATT_OTA_UUID_STR              "50484F4E-5334-3000-0004-000000000000"

/* Little-endian 16-byte expansion matching 50484F4E-5334-3000-<u16>-000000000000 */
#define PHON_UUID128_LE(u16)                                                      \
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,                                     \
    (uint8_t)((uint16_t)(u16) & 0xFFU),                                           \
    (uint8_t)(((uint16_t)(u16) >> 8U) & 0xFFU),                                   \
    0x00U, 0x30U, 0x34U, 0x53U, 0x4EU, 0x4FU, 0x48U, 0x50U

/* Standard BLE device names */
#define PHON_BLE_NAME_DEFAULT               "Phon"
#define PHON_BLE_NAME_LE_DEFAULT            "Phon LE"
#define PHON_BLE_NAME_CLASSIC               "Phon-S40"
#define PHON_BLE_NAME_LE                    "Phon-S40 LE"
#define PHON_DEVICE_NAME_MAX_BYTES          28U /* Leaves room for " LE" (<= 31 B BLE ADV/GAP) */

/* Negotiated High-Speed BLE Link Parameters */
#define PHON_BLE_DEFAULT_ATT_MTU            517U
#define PHON_BLE_MAX_ATT_VALUE_LEN          512U
#define PHON_BLE_DLE_TX_OCTETS              251U
#define PHON_BLE_DLE_TX_TIME_US             2120U
#define PHON_GATT_OTA_WINDOW_BYTES          4096U
#define PHON_GATT_OTA_MAX_CHUNK_BYTES       508U

/* "PH" v1 Binary Packet Envelope (7B header + N payload + 2B CRC-16/CCITT-FALSE) */
#define PHON_FRAME_MAGIC_0                  0x50U /* 'P' */
#define PHON_FRAME_MAGIC_1                  0x48U /* 'H' */
#define PHON_PROTO_VER                      0x01U
#define PHON_GATT_HEADER_SIZE               7U
#define PHON_GATT_CRC_SIZE                  2U
#define PHON_GATT_OVERHEAD_SIZE             (PHON_GATT_HEADER_SIZE + PHON_GATT_CRC_SIZE)
#define PHON_GATT_MAX_FRAME_SIZE            PHON_BLE_MAX_ATT_VALUE_LEN
#define PHON_GATT_MAX_PAYLOAD               (PHON_GATT_MAX_FRAME_SIZE - PHON_GATT_OVERHEAD_SIZE)

#define PHON_RSP_FLAG                       0x80U
#define PHON_EVT_NOTIFY                     0x7FU

/* Firmware version reported in GET_DEVICE_STATE */
#define PHON_FW_VER_MAJOR                   1U
#define PHON_FW_VER_MINOR                   0U
#define PHON_FW_VER_PATCH                   0U

/* Wire payload & PEQ / Cue constants */
#define PHON_GATT_PEQ_MAX_BATCH_PER_PACKET  31U
#define PHON_GATT_PEQ_WIRE_BAND_BYTES       16U
#define PHON_PEQ_MAX_BANDS                  64U
#define PHON_PEQ_CH_LEFT                    0x01U
#define PHON_PEQ_CH_RIGHT                   0x02U
#define PHON_PEQ_CH_BOTH                    0x03U
#define PHON_DEVICE_STATE_WIRE_BYTES        24U
#define PHON_CAPABILITIES_WIRE_BYTES        16U
#define PHON_AURACAST_SOURCE_WIRE_BYTES     32U
#define PHON_CUE_CONFIG_WIRE_BYTES          6U
#ifndef PHON_CUE_DEFAULT_VOL_PCT
#define PHON_CUE_DEFAULT_VOL_PCT            60U
#endif
#define PHON_CUE_MASK_ALL                   0x0000FFFFUL

/* ANC Q14 attenuation depth targets */
#define PHON_ANC_GAIN_Q14_OFF               0x0000U
#define PHON_ANC_GAIN_Q14_MILD              0x2000U
#define PHON_ANC_GAIN_Q14_MODERATE          0x3000U
#define PHON_ANC_GAIN_Q14_DEEP              0x4000U

typedef enum {
    PHON_ANC_OFF          = 0,
    PHON_ANC_ON           = 1,
    PHON_ANC_TRANSPARENCY = 2,
    PHON_ANC_ADAPTIVE     = 3
} phon_anc_mode_t;

typedef enum {
    PHON_ANC_DEPTH_MILD     = 1,
    PHON_ANC_DEPTH_MODERATE = 2,
    PHON_ANC_DEPTH_DEEP     = 3
} phon_anc_depth_t;

typedef enum {
    PHON_AUDIO_MODE_CLASSIC_LDAC    = 0,
    PHON_AUDIO_MODE_CLASSIC_AAC_SBC = 1,
    PHON_AUDIO_MODE_LE_UNICAST_CIS  = 2,
    PHON_AUDIO_MODE_AURACAST_BIS    = 3
} phon_bt_audio_mode_t;

typedef enum {
    PHON_CODEC_IDLE     = 0,
    PHON_CODEC_SBC      = 1,
    PHON_CODEC_AAC      = 2,
    PHON_CODEC_LDAC     = 3,
    PHON_CODEC_LC3_CIS  = 4,
    PHON_CODEC_LC3_BIS  = 5,
    PHON_CODEC_HFP_MSBC = 6,
    PHON_CODEC_UAC_PCM  = 7
} phon_active_codec_t;

typedef enum {
    PHON_BIQUAD_PEAKING    = 0,
    PHON_BIQUAD_LOW_SHELF  = 1,
    PHON_BIQUAD_HIGH_SHELF = 2,
    PHON_BIQUAD_LPF        = 3,
    PHON_BIQUAD_HPF        = 4,
    PHON_BIQUAD_NOTCH      = 5,
    PHON_BIQUAD_BANDPASS   = 6,
    PHON_BIQUAD_ALLPASS    = 7
} phon_biquad_type_t;

typedef enum {
    PHON_SLEEP_TIER_ACTIVE          = 0,
    PHON_SLEEP_TIER_LIGHT_IDLE      = 1,
    PHON_SLEEP_TIER_LAYFLAT_STANDBY = 2,
    PHON_SLEEP_TIER_DEEP_SLEEP      = 3
} phon_sleep_tier_t;

typedef enum {
    PHON_GESTURE_NONE       = 0,
    PHON_GESTURE_NOD        = 1,
    PHON_GESTURE_SHAKE      = 2,
    PHON_GESTURE_DOUBLE_TAP = 3,
    PHON_GESTURE_PICKUP     = 4
} phon_gesture_t;

#define PHON_GESTURE_MASK_NOD               (1U << 0)
#define PHON_GESTURE_MASK_SHAKE             (1U << 1)
#define PHON_GESTURE_MASK_DOUBLE_TAP        (1U << 2)
#define PHON_GESTURE_MASK_PICKUP            (1U << 3)
#define PHON_GESTURE_MASK_ALL               0x0FU

typedef enum {
    PHON_OP_GET_DEVICE_STATE       = 0x01,
    PHON_OP_SET_ANC_MODE           = 0x02,
    PHON_OP_SET_AUDIO_MODE         = 0x03,
    PHON_OP_AURACAST_CONTROL       = 0x04,
    PHON_OP_GET_CAPABILITIES       = 0x05,
    PHON_OP_DEVICE_NAME            = 0x06, /* 0B=GET, 1..28B UTF-8=SET -> returns UTF-8 name */
    PHON_OP_GET_BUILD_INFO         = 0x07, /* 0B=GET -> build version/git hash, model name, bank status */
    PHON_OP_PNP_ID_CFG             = 0x08, /* 0B=GET, 8B=SET -> [en:1, src:1, vid:2LE, pid:2LE, ver:2LE] */

    PHON_OP_PEQ_SET_PREAMP         = 0x10,
    PHON_OP_PEQ_SET_BANDS_BATCH    = 0x11,
    PHON_OP_PEQ_COMMIT             = 0x12,
    PHON_OP_PEQ_DRIVER_COMP_TOGGLE = 0x13,
    PHON_OP_PEQ_STUDIO_CMD         = 0x14,
    PHON_OP_PSYCHO_CFG             = 0x15,
    PHON_OP_CONVOLVER_CMD          = 0x16,

    PHON_OP_SLEEP_AND_GESTURE_CFG  = 0x20,
    PHON_OP_SMART_ANC_SET_CFG      = 0x21,
    PHON_OP_SMART_ANC_GET_CFG      = 0x22,
    PHON_OP_SMART_ANC_GET_TELEM    = 0x23,
    PHON_OP_FIT_CALIB_CMD          = 0x24,
    PHON_OP_MULTIPOINT_CMD         = 0x25,
    PHON_OP_PAIRING_PROTO_CMD      = 0x26,
    PHON_OP_FIND_MY_CMD            = 0x27,

    PHON_OP_OTA_BEGIN              = 0x30,
    PHON_OP_OTA_DATA               = 0x31,
    PHON_OP_OTA_FINALIZE           = 0x32,
    PHON_OP_OTA_ROLLBACK           = 0x33,
    PHON_OP_REBOOT_MASKROM_DFU     = 0x34,
    PHON_OP_READ_CRASH_DUMP        = 0x35,
    PHON_OP_HW1_DIAG_PROBE         = 0x36,
    PHON_OP_SWITCH_BANK            = 0x37, /* 5B: [target_bank(1|2), "BNK!"] non-destructive bank switch */
    PHON_OP_READ_DEVICE_LOGS       = 0x38, /* 4B: [offset:u16_le, max_bytes:u16_le] runtime log ring */

    PHON_OP_SET_CUE_CONFIG         = 0x42,
    PHON_OP_GET_CUE_CONFIG         = 0x43
} phon_gatt_opcode_t;

/* Actions & flags for PHON_OP_PEQ_STUDIO_CMD (0x14) */
#define PHON_PEQ_STUDIO_ACT_GET_STATE        0x00U
#define PHON_PEQ_STUDIO_ACT_LIVE_DELTA_APPLY 0x01U
#define PHON_PEQ_STUDIO_ACT_SAVE_TO_FLASH    0x02U
#define PHON_PEQ_STUDIO_ACT_REVERT_SAVED     0x03U
#define PHON_PEQ_STUDIO_ACT_RESET_FLAT       0x04U
#define PHON_PEQ_STUDIO_ACT_GET_BANDS        0x05U
#define PHON_PEQ_STUDIO_MAX_DELTA_BANDS      30U
#define PHON_PEQ_STUDIO_MAX_READ_BANDS       28U

/* Layer tag in wire band b[2] bits [5:4] (bit 0 = enabled) */
#define PHON_PEQ_STUDIO_BAND_EN_MASK         0x01U
#define PHON_PEQ_STUDIO_LAYER_TAG_SHIFT      4U
#define PHON_PEQ_STUDIO_LAYER_TAG_MASK       0x03U
#define PHON_PEQ_STUDIO_LAYER_TAG_LEGACY     0U
#define PHON_PEQ_STUDIO_LAYER_TAG_USER       1U
#define PHON_PEQ_STUDIO_LAYER_TAG_AUTOEQ     2U
#define PHON_PEQ_STUDIO_LAYER_TAG_EMULATION  3U

#define PHON_PEQ_STUDIO_REQ_BYPASS           (1U << 0)
#define PHON_PEQ_STUDIO_REQ_AUTO_PREAMP      (1U << 1)
#define PHON_PEQ_STUDIO_REQ_REPLACE_ALL      (1U << 2)
#define PHON_PEQ_STUDIO_REQ_APPLY_PREAMP     (1U << 3)

#define PHON_PEQ_STUDIO_RSP_BYPASS           (1U << 0)
#define PHON_PEQ_STUDIO_RSP_AUTO_PREAMP      (1U << 1)
#define PHON_PEQ_STUDIO_RSP_DIRTY            (1U << 2)
#define PHON_PEQ_STUDIO_RSP_FACTORY_COMP     (1U << 3)

typedef enum {
    PHON_PEQ_SOLO_OFF      = 0,
    PHON_PEQ_SOLO_BANDPASS = 1,
    PHON_PEQ_SOLO_ISOLATE  = 2
} phon_peq_solo_mode_t;

/* Wire constants for PHON_OP_PSYCHO_CFG (0x15) */
#define PHON_PSYCHO_CFG_WIRE_BYTES           20U
#define PHON_PSYCHO_FLAG_LOUDNESS_EN         (1U << 0)
#define PHON_PSYCHO_FLAG_SPATIAL_MS_EN       (1U << 1)
#define PHON_PSYCHO_FLAG_TUBE_EN             (1U << 2)
#define PHON_PSYCHO_FLAG_PBASS_EN            (1U << 3)
#define PHON_PSYCHO_FLAG_LOUD_HEADROOM       (1U << 4)
#define PHON_PSYCHO_FLAG_MS_CLIP_PROTECT     (1U << 5)
#define PHON_PSYCHO_VOL_FOLLOW_A2DP          0xFFU

typedef enum {
    PHON_BS2B_OFF          = 0,
    PHON_BS2B_DEFAULT_700  = 1,
    PHON_BS2B_CMOY         = 2,
    PHON_BS2B_JMEIER       = 3,
    PHON_BS2B_CUSTOM       = 4
} phon_bs2b_preset_t;

/* Actions & formats for PHON_OP_CONVOLVER_CMD (0x16) */
#define PHON_CONV_ACT_GET_STATUS             0x00U
#define PHON_CONV_ACT_SET_PARAMS             0x01U
#define PHON_CONV_ACT_UPLOAD_BEGIN           0x02U
#define PHON_CONV_ACT_UPLOAD_CHUNK           0x03U
#define PHON_CONV_ACT_UPLOAD_COMMIT          0x04U
#define PHON_CONV_ACT_CLEAR_IR               0x05U
#define PHON_CONV_FMT_PCM16_LE               0x00U
#define PHON_CONV_FMT_WAV_IRS                0x01U
#define PHON_CONV_MAX_CHUNK_BYTES            480U

/* Peripheral config (0x20): 6B legacy & 16B extended */
#define PHON_PERIPH_CFG_LEGACY_WIRE_BYTES    6U
#define PHON_PERIPH_CFG_EXT_WIRE_BYTES       16U
#define PHON_TOUCH_FLAG_ENABLED              (1U << 0)
#define PHON_TOUCH_FLAG_PALM_TRANSPARENCY    (1U << 1)
#define PHON_TOUCH_FLAG_TAP_ENABLED          (1U << 2)
#define PHON_TOUCH_FLAG_PALM_DUCK_MEDIA      (1U << 3)
#define PHON_LED_COLOR_RED                   (1U << 0)
#define PHON_LED_COLOR_WHITE                 (1U << 1)
#define PHON_IMU_FLAG_WEAR_DETECT            (1U << 0)
#define PHON_IMU_FLAG_WEAR_AUTO_PAUSE        (1U << 1)
#define PHON_IMU_FLAG_WEAR_AUTO_ANC          (1U << 2)
#define PHON_IMU_FLAG_HEAD_SHAKE_SPEAK_GATE  (1U << 3)

typedef enum {
    PHON_LED_MODE_OFF_SILENT    = 0,
    PHON_LED_MODE_MINIMAL       = 1,
    PHON_LED_MODE_STANDARD      = 2,
    PHON_LED_MODE_CHARGING_ONLY = 3
} phon_led_mode_t;

/* Ecosystem wire constants (0x25 Multipoint, 0x26 Fast/Swift Pair, 0x27 Find-My) */
#define PHON_MP_ACT_GET_STATE                0x00U
#define PHON_MP_ACT_SET_CFG                  0x01U
#define PHON_MP_ACT_SWITCH_ACTIVE            0x02U
#define PHON_MP_ACT_DISCONNECT_HOST          0x03U
#define PHON_MP_HOST_WIRE_BYTES              36U
#define PHON_MP_MAX_HOSTS                    2U
#define PHON_MP_POLICY_CALL_PRIO             0U
#define PHON_MP_POLICY_LAST_ACTIVE           1U
#define PHON_MP_POLICY_MANUAL_LOCK           2U
#define PHON_MP_HOST_FLAG_CONNECTED          (1U << 0)
#define PHON_MP_HOST_FLAG_A2DP_STREAMING     (1U << 1)
#define PHON_MP_HOST_FLAG_HFP_CALL_ACTIVE    (1U << 2)
#define PHON_MP_HOST_FLAG_ACTIVE_AUDIO       (1U << 3)
#define PHON_MP_HOST_FLAG_PAIRED_SLOT        (1U << 4)

#define PHON_PAIR_ACT_GET_CFG                0x00U
#define PHON_PAIR_ACT_SET_CFG                0x01U
#define PHON_PAIR_ACT_SET_FP_KEY             0x02U
#define PHON_PAIR_CFG_WIRE_BYTES             40U
#define PHON_PAIR_FP_KEY_BYTES               32U
#define PHON_PAIR_FLAG_FP_EN                 (1U << 0)
#define PHON_PAIR_FLAG_SP_EN                 (1U << 1)
#define PHON_PAIR_FLAG_FP_KEY_LOADED         (1U << 2)
#define PHON_PAIR_FLAG_FP_DISC_ONLY          (1U << 3)

typedef enum {
    PHON_SWIFT_PAIR_ICON_HEADPHONES = 0,
    PHON_SWIFT_PAIR_ICON_EARBUDS    = 1
} phon_swift_pair_icon_t;

#define PHON_FINDMY_ACT_GET_STATE            0x00U
#define PHON_FINDMY_ACT_SET_SIREN            0x01U
#define PHON_FINDMY_ACT_SET_BEACON_CFG       0x02U
#define PHON_FINDMY_ACT_SET_BEACON_KEY       0x03U
#define PHON_FINDMY_STATE_WIRE_BYTES         16U
#define PHON_FINDMY_NET_APPLE                0U
#define PHON_FINDMY_NET_GOOGLE               1U
#define PHON_FINDMY_FLAG_SIREN_ON            (1U << 0)
#define PHON_FINDMY_FLAG_APPLE_EN            (1U << 1)
#define PHON_FINDMY_FLAG_GOOGLE_EN           (1U << 2)
#define PHON_FINDMY_FLAG_PERIODIC_WAKE       (1U << 3)
#define PHON_FINDMY_FLAG_APPLE_KEY_LOADED    (1U << 4)
#define PHON_FINDMY_FLAG_GOOGLE_KEY_LOADED   (1U << 5)

/* Extra status bits in GET_DEVICE_STATE charging_flags byte */
#define PHON_DEV_FLAG_CHARGING               (1U << 0)
#define PHON_DEV_FLAG_VBUS_PRESENT           (1U << 1)
#define PHON_DEV_FLAG_FULL_LATCHED           (1U << 2)
#define PHON_DEV_FLAG_UNREAD_CRASH           (1U << 3)
#define PHON_DEV_FLAG_SILENT_CRASH_BOOT      (1U << 4)

/* Actions for PHON_OP_HW1_DIAG_PROBE (0x36) */
#define PHON_HW1_ACT_GET_RESULT              0x00U
#define PHON_HW1_ACT_START_PROBE             0x01U
#define PHON_HW1_ACT_GET_POWER               0x02U

typedef enum {
    PHON_GATT_STATUS_OK                = 0x00,
    PHON_GATT_STATUS_ERR_BAD_MAGIC     = 0x01,
    PHON_GATT_STATUS_ERR_BAD_VERSION   = 0x02,
    PHON_GATT_STATUS_ERR_BAD_CRC       = 0x03,
    PHON_GATT_STATUS_ERR_BAD_LEN       = 0x04,
    PHON_GATT_STATUS_ERR_UNKNOWN_OP    = 0x05,
    PHON_GATT_STATUS_ERR_INVALID_ARG   = 0x06,
    PHON_GATT_STATUS_ERR_STATE         = 0x07,
    PHON_GATT_STATUS_ERR_HW_FAIL       = 0x08,
    PHON_GATT_STATUS_ERR_BUF_TOO_SMALL = 0x09,
    PHON_GATT_STATUS_PENDING           = 0x0A
} phon_gatt_status_t;

typedef enum {
    PHON_AURACAST_ACT_STOP        = 0x00,
    PHON_AURACAST_ACT_SCAN_START  = 0x01,
    PHON_AURACAST_ACT_SCAN_STOP   = 0x02,
    PHON_AURACAST_ACT_JOIN        = 0x03,
    PHON_AURACAST_ACT_GET_SOURCES = 0x04
} phon_auracast_action_t;

typedef enum {
    PHON_AURACAST_STATE_IDLE       = 0,
    PHON_AURACAST_STATE_SCANNING   = 1,
    PHON_AURACAST_STATE_PA_SYNCED  = 2,
    PHON_AURACAST_STATE_CODE_REQ   = 3,
    PHON_AURACAST_STATE_BIG_SYNCED = 4
} phon_auracast_state_t;

typedef enum {
    PHON_EVT_GESTURE_DETECTED   = 0x01,
    PHON_EVT_BATTERY_CHANGED    = 0x02,
    PHON_EVT_ANC_MODE_CHANGED   = 0x03,
    PHON_EVT_AUDIO_MODE_CHANGED = 0x04,
    PHON_EVT_AURACAST_STATE     = 0x05,
    PHON_EVT_SLEEP_TIER_CHANGED = 0x06,
    PHON_EVT_OTA_WINDOW_ACK     = 0x07,
    PHON_EVT_SMART_ANC_STATE    = 0x08,
    PHON_EVT_MULTIPOINT_CHANGED = 0x09
} phon_gatt_event_id_t;

typedef struct PHON_PACKED {
    uint8_t  fw_ver_major;
    uint8_t  fw_ver_minor;
    uint8_t  fw_ver_patch;
    uint8_t  active_bank;
    uint8_t  battery_pct;
    uint16_t battery_mv;
    uint8_t  charging_flags;
    uint8_t  audio_mode;
    uint8_t  active_codec;
    uint32_t sample_rate_hz;
    uint8_t  anc_mode;
    uint8_t  anc_depth;
    uint8_t  wind_noise_cancel;
    uint8_t  sleep_tier;
    uint8_t  imu_status;
    uint8_t  auracast_state;
    uint32_t auracast_broadcast_id;
} phon_device_state_snapshot_t;

PHON_STATIC_ASSERT(sizeof(phon_device_state_snapshot_t) == PHON_DEVICE_STATE_WIRE_BYTES,
                   "phon_device_state_snapshot_t must be 24 bytes");

typedef struct PHON_PACKED {
    uint32_t broadcast_id;
    int8_t   rssi_dbm;
    uint8_t  encrypted;
    char     broadcast_name[26];
} phon_auracast_source_entry_t;

PHON_STATIC_ASSERT(sizeof(phon_auracast_source_entry_t) == PHON_AURACAST_SOURCE_WIRE_BYTES,
                   "phon_auracast_source_entry_t must be 32 bytes");

typedef struct PHON_PACKED {
    uint8_t  enabled;
    uint8_t  volume_pct;
    uint32_t enabled_mask;
} phon_cue_config_wire_t;

PHON_STATIC_ASSERT(sizeof(phon_cue_config_wire_t) == PHON_CUE_CONFIG_WIRE_BYTES,
                   "phon_cue_config_wire_t must be 6 bytes");

typedef struct PHON_PACKED {
    uint16_t model_id;
    uint8_t  hw_rev;
    uint8_t  max_peq_bands;
    uint8_t  factory_peq_bands;
    uint8_t  anc_depth_levels;
    uint8_t  supported_codecs_mask;
    uint8_t  reserved;
    uint64_t feature_flags;
} phon_capabilities_wire_t;

PHON_STATIC_ASSERT(sizeof(phon_capabilities_wire_t) == PHON_CAPABILITIES_WIRE_BYTES,
                   "phon_capabilities_wire_t must be 16 bytes");

/* PHON_OP_GET_CAPABILITIES (0x05) constants */
/* Generic / platform-neutral Phon board ID (avoids 0..25 / 100..110 Haylou ModelId values) */
#define PHON_MODEL_ID_GENERIC               0x0100U
#define PHON_MODEL_ID_S40                   18U
#define PHON_HW_REV                         1U
#define PHON_MAX_PEQ_BANDS                  64U
#define PHON_FACTORY_PEQ_BANDS              10U
#define PHON_ANC_DEPTH_LEVELS               3U

#define PHON_CODEC_MASK_SBC                 (1U << 0)
#define PHON_CODEC_MASK_AAC                 (1U << 1)
#define PHON_CODEC_MASK_LDAC                (1U << 2)
#define PHON_CODEC_MASK_LC3_CIS             (1U << 3)
#define PHON_CODEC_MASK_LC3_BIS             (1U << 4)
#define PHON_CODEC_MASK_HFP_MSBC            (1U << 5)
#define PHON_CODEC_MASK_UAC_PCM             (1U << 6)
#define PHON_SUPPORTED_CODECS_STANDARD      0x7FU
#define PHON_S40_SUPPORTED_CODECS           PHON_SUPPORTED_CODECS_STANDARD

#define PHON_CAP_FEAT_SINGLE_BATTERY        (1ULL << 0)
#define PHON_CAP_FEAT_TWS_BATTERY           (1ULL << 1)
#define PHON_CAP_FEAT_ANC_FIXED             (1ULL << 2)
#define PHON_CAP_FEAT_ANC_TRANSPARENCY      (1ULL << 3)
#define PHON_CAP_FEAT_ANC_ADAPTIVE          (1ULL << 4)
#define PHON_CAP_FEAT_ANC_DEPTH             (1ULL << 5)
#define PHON_CAP_FEAT_ANC_WIND_CANCEL       (1ULL << 6)
#define PHON_CAP_FEAT_HW_PEQ                (1ULL << 7)
#define PHON_CAP_FEAT_INDEPENDENT_LR_PEQ    (1ULL << 8)
#define PHON_CAP_FEAT_FACTORY_CURVE_TOGGLE  (1ULL << 9)
#define PHON_CAP_FEAT_AUDIO_MODE_SWITCH     (1ULL << 10)
#define PHON_CAP_FEAT_LE_AUDIO_UNICAST      (1ULL << 11)
#define PHON_CAP_FEAT_AURACAST_SINK         (1ULL << 12)
#define PHON_CAP_FEAT_IMU_GESTURES          (1ULL << 13)
#define PHON_CAP_FEAT_WEAR_DETECTION        (1ULL << 14)
#define PHON_CAP_FEAT_SMART_SLEEP_P11       (1ULL << 15)
#define PHON_CAP_FEAT_CUSTOM_CUES           (1ULL << 16)
#define PHON_CAP_FEAT_SIGNED_DUALBANK_OTA   (1ULL << 17)
#define PHON_CAP_FEAT_CRASH_DUMP_READ       (1ULL << 18)
#define PHON_CAP_FEAT_MASKROM_DFU_REBOOT    (1ULL << 19)
#define PHON_CAP_FEAT_QUIET_ROOM_ANC        (1ULL << 20)
#define PHON_CAP_FEAT_HOOD_MODE             (1ULL << 21)
#define PHON_CAP_FEAT_FIT_SEAL_CALIB        (1ULL << 22)
#define PHON_CAP_FEAT_ANTI_SHOCK_DRC        (1ULL << 23)
#define PHON_CAP_FEAT_HUM_NOTCH_TRACKER     (1ULL << 24)
#define PHON_CAP_FEAT_SPEAK_TO_CHAT         (1ULL << 25)
#define PHON_CAP_FEAT_TRANSPARENCY_PROFILES (1ULL << 26)
#define PHON_CAP_FEAT_PEQ_STUDIO_FAST_DELTA (1ULL << 27)
#define PHON_CAP_FEAT_PSYCHOACOUSTICS       (1ULL << 28)
#define PHON_CAP_FEAT_CONVOLVER_48K         (1ULL << 29)
#define PHON_CAP_FEAT_TOUCH_PALM_DUAL_LED   (1ULL << 30)
#define PHON_CAP_FEAT_MULTIPOINT            (1ULL << 31)
#define PHON_CAP_FEAT_FAST_SWIFT_PAIR       (1ULL << 32)
#define PHON_CAP_FEAT_FIND_MY_BEACONS       (1ULL << 33)
#define PHON_CAP_FEAT_DEVICE_RENAME         (1ULL << 34)
#define PHON_CAP_FEAT_BUILD_INFO            (1ULL << 35)
#define PHON_CAP_FEAT_BANK_SWITCH           (1ULL << 36)
#define PHON_CAP_FEAT_DEVICE_LOGS           (1ULL << 37)
#define PHON_CAP_FEAT_PNP_SPOOF             (1ULL << 38)

/* PHON_OP_PNP_ID_CFG (0x08) wire constants */
#define PHON_PNP_CFG_WIRE_BYTES             8U
#define PHON_PNP_SRC_BT_SIG                 0x01U
#define PHON_PNP_SRC_USB_IF                 0x02U

/* PHON_OP_GET_BUILD_INFO (0x07) flags & string caps */
#define PHON_BUILD_FLAG_RELEASE             (1U << 0)
#define PHON_BUILD_FLAG_DIRTY               (1U << 1)
#define PHON_BANK_FLAG_BANK1_VALID          (1U << 0)
#define PHON_BANK_FLAG_BANK2_VALID          (1U << 1)
#define PHON_BUILD_INFO_FIXED_BYTES         10U
#define PHON_BUILD_STR_MAX_BYTES            32U
#define PHON_MODEL_NAME_MAX_BYTES           32U

#define PHON_FEATURE_FLAGS_STANDARD (                                                   \
    PHON_CAP_FEAT_SINGLE_BATTERY | PHON_CAP_FEAT_ANC_FIXED |                            \
    PHON_CAP_FEAT_ANC_TRANSPARENCY | PHON_CAP_FEAT_ANC_ADAPTIVE |                       \
    PHON_CAP_FEAT_ANC_DEPTH | PHON_CAP_FEAT_ANC_WIND_CANCEL |                           \
    PHON_CAP_FEAT_HW_PEQ | PHON_CAP_FEAT_INDEPENDENT_LR_PEQ |                           \
    PHON_CAP_FEAT_FACTORY_CURVE_TOGGLE | PHON_CAP_FEAT_AUDIO_MODE_SWITCH |              \
    PHON_CAP_FEAT_LE_AUDIO_UNICAST | PHON_CAP_FEAT_AURACAST_SINK |                      \
    PHON_CAP_FEAT_IMU_GESTURES | PHON_CAP_FEAT_SMART_SLEEP_P11 |                        \
    PHON_CAP_FEAT_CUSTOM_CUES | PHON_CAP_FEAT_SIGNED_DUALBANK_OTA |                     \
    PHON_CAP_FEAT_CRASH_DUMP_READ | PHON_CAP_FEAT_MASKROM_DFU_REBOOT |                  \
    PHON_CAP_FEAT_QUIET_ROOM_ANC | PHON_CAP_FEAT_HOOD_MODE |                            \
    PHON_CAP_FEAT_FIT_SEAL_CALIB | PHON_CAP_FEAT_ANTI_SHOCK_DRC |                       \
    PHON_CAP_FEAT_HUM_NOTCH_TRACKER | PHON_CAP_FEAT_SPEAK_TO_CHAT |                     \
    PHON_CAP_FEAT_TRANSPARENCY_PROFILES | PHON_CAP_FEAT_PEQ_STUDIO_FAST_DELTA |         \
    PHON_CAP_FEAT_PSYCHOACOUSTICS | PHON_CAP_FEAT_CONVOLVER_48K |                       \
    PHON_CAP_FEAT_TOUCH_PALM_DUAL_LED | PHON_CAP_FEAT_MULTIPOINT |                      \
    PHON_CAP_FEAT_FAST_SWIFT_PAIR | PHON_CAP_FEAT_FIND_MY_BEACONS |                     \
    PHON_CAP_FEAT_DEVICE_RENAME | PHON_CAP_FEAT_BUILD_INFO |                            \
    PHON_CAP_FEAT_BANK_SWITCH | PHON_CAP_FEAT_DEVICE_LOGS |                             \
    PHON_CAP_FEAT_PNP_SPOOF)

#define PHON_S40_FEATURE_FLAGS              PHON_FEATURE_FLAGS_STANDARD

/* Alignment-safe little-endian wire codec helpers */
static inline uint16_t phon_wire_rd_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

static inline uint32_t phon_wire_rd_le32(const uint8_t *p)
{
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8U) |
           ((uint32_t)p[2] << 16U) |
           ((uint32_t)p[3] << 24U);
}

static inline void phon_wire_wr_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8U) & 0xFFU);
}

static inline void phon_wire_wr_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8U) & 0xFFU);
    p[2] = (uint8_t)((v >> 16U) & 0xFFU);
    p[3] = (uint8_t)((v >> 24U) & 0xFFU);
}

/* CRC-16/CCITT-FALSE (poly=0x1021, init=0xFFFF, xorout=0x0000) for GATT frames */
static inline uint16_t phon_crc16_ccitt(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFU;
    if (data == NULL) {
        return crc;
    }
    for (size_t i = 0U; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8U);
        for (uint8_t b = 0U; b < 8U; b++) {
            crc = ((crc & 0x8000U) != 0U)
                      ? (uint16_t)((crc << 1U) ^ 0x1021U)
                      : (uint16_t)(crc << 1U);
        }
    }
    return crc;
}

/* CRC-16/XMODEM (poly=0x1021, init=0x0000, xorout=0x0000) for OTA & crash dumps */
static inline uint16_t phon_crc16_xmodem_update(uint16_t crc, const uint8_t *data, size_t len)
{
    if (data == NULL) {
        return crc;
    }
    for (size_t i = 0U; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8U);
        for (uint8_t b = 0U; b < 8U; b++) {
            crc = ((crc & 0x8000U) != 0U)
                      ? (uint16_t)((crc << 1U) ^ 0x1021U)
                      : (uint16_t)(crc << 1U);
        }
    }
    return crc;
}

static inline uint16_t phon_crc16_xmodem(const uint8_t *data, size_t len)
{
    return phon_crc16_xmodem_update(0x0000U, data, len);
}

#ifdef __cplusplus
}
#endif

#endif /* PHON_PROTO_GATT_WIRE_H */
