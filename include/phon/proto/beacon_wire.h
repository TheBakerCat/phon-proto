/*
 * Phon Wire Protocol — BLE Manufacturer Beacon Wire Specification
 * Pure C11 / C++20 header (zero firmware-internal dependencies).
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PHON_PROTO_BEACON_WIRE_H
#define PHON_PROTO_BEACON_WIRE_H

#include <stdint.h>
#include "phon/proto/smart_anc_wire.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PHON_BEACON_AD_TYPE_MFG         0xFFU
#define PHON_BEACON_MFG_ID              0x464FU
#define PHON_BEACON_MFG_ID_LO           0x4FU
#define PHON_BEACON_MFG_ID_HI           0x46U
#define PHON_BEACON_VER                 1U
/*
 * Beacon product codes carried in the 13-byte 0x464F manufacturer advertisement.
 * Note: PHON_BEACON_MODEL_S40 (0x0040) is the 16-bit Find-My / beacon product code
 * advertised on the air in manufacturer AD frames, whereas PHON_MODEL_ID_S40 (18U)
 * in gatt_wire.h is the GATT capabilities ModelId enum value. Both map to S40.
 */
#define PHON_BEACON_MODEL_GENERIC       0x0000U
#define PHON_BEACON_MODEL_S40           0x0040U
#define PHON_BEACON_BATTERY_UNKNOWN     0xFFU

#define PHON_BEACON_FLAG_CONNECTABLE    (1U << 0)
#define PHON_BEACON_FLAG_TENTATIVE      (1U << 1)
#define PHON_BEACON_FLAG_CHARGING       (1U << 2)
#define PHON_BEACON_FLAG_TWS_DUAL_BAT   (1U << 3)

#define PHON_BEACON_MFG_PAYLOAD_BYTES   9U
#define PHON_BEACON_AD_BYTES            13U
#define PHON_BEACON_AD_LEN_FIELD        12U

/* 9-byte manufacturer payload following 2-byte little-endian Company ID (0x464F) */
typedef struct PHON_PACKED {
    uint8_t  beacon_ver;        /* +0: PHON_BEACON_VER (1) */
    uint16_t model_id;          /* +1..2: little-endian beacon product code (0x0000 = generic, 0x0040 = S40) */
    uint8_t  proto_ver;         /* +3: protocol version (1) */
    uint8_t  flags;             /* +4: PHON_BEACON_FLAG_* bits 0..3 */
    uint8_t  battery_pct;       /* +5: 0..100 or 0xFF = unknown */
    uint16_t feature_hint_lo16; /* +6..7: low 16 bits of capability feature_flags */
    uint8_t  reserved;          /* +8: 0x00 */
} phon_beacon_mfg_payload_t;

PHON_STATIC_ASSERT(sizeof(phon_beacon_mfg_payload_t) == PHON_BEACON_MFG_PAYLOAD_BYTES,
                   "phon_beacon_mfg_payload_t must be 9 bytes");

/* Complete 13-byte BLE AD Manufacturer Specific Data structure */
typedef struct PHON_PACKED {
    uint8_t                   ad_len;  /* +0: 12 (1B type + 2B mfg_id + 9B payload) */
    uint8_t                   ad_type; /* +1: 0xFF (Manufacturer Specific Data) */
    uint16_t                  mfg_id;  /* +2..3: PHON_BEACON_MFG_ID (0x464F LE) */
    phon_beacon_mfg_payload_t payload; /* +4..12: 9-byte Phon beacon payload */
} phon_beacon_ad_t;

PHON_STATIC_ASSERT(sizeof(phon_beacon_ad_t) == PHON_BEACON_AD_BYTES,
                   "phon_beacon_ad_t must be 13 bytes");

#ifdef __cplusplus
}
#endif

#endif /* PHON_PROTO_BEACON_WIRE_H */
