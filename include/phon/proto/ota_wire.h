/*
 * Phon Wire Protocol — Dual-Bank OTA Container & Tentative Boot Wire Spec
 * Pure C11 / C++20 header (zero firmware-internal dependencies).
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PHON_PROTO_OTA_WIRE_H
#define PHON_PROTO_OTA_WIRE_H

#include <stdint.h>
#include "phon/proto/smart_anc_wire.h"

#ifdef __cplusplus
extern "C" {
#endif

/* .phonota 128-byte signed container constants */
#define PHON_OTA_CONTAINER_HDR_BYTES    128U
#define PHON_OTA_MAGIC_0                0x50U /* 'P' */
#define PHON_OTA_MAGIC_1                0x48U /* 'H' */
#define PHON_OTA_MAGIC_2                0x4FU /* 'O' */
#define PHON_OTA_MAGIC_3                0x4EU /* 'N' */
#define PHON_OTA_MAGIC_4                0x4FU /* 'O' */
#define PHON_OTA_MAGIC_5                0x54U /* 'T' */
#define PHON_OTA_MAGIC_6                0x41U /* 'A' */
#define PHON_OTA_MAGIC_7                0x01U /* v1  */
#define PHON_OTA_MAGIC_INIT             { 0x50U, 0x48U, 0x4FU, 0x4EU, 0x4FU, 0x54U, 0x41U, 0x01U }

#define PHON_OTA_HW_ID_JL708N_INIT      { 0x4EU, 0x38U, 0x30U, 0x37U, 0x4CU, 0x4AU, 0x00U, 0x00U }
#define PHON_OTA_HW_ID_JL708N_LE        0x00004A4C3730384EULL

#define PHON_OTA_MAX_IMAGE_SIZE         0x0F7000UL
#define PHON_OTA_CHIP_KEY_DEFAULT       0x3496U
#define PHON_OTA_HDR_CRC_COVER_BYTES    30U

/* Streaming OTA transport window & chunk constants */
#define PHON_OTA_WINDOW_BYTES           4096U
#define PHON_OTA_MAX_CHUNK_BYTES        508U
#define PHON_OTA_FRAMED_CHUNK_MAX_BYTES 499U
#define PHON_OTA_ABORT_MARKER           0xABU

#define PHON_OTA_BEGIN_FLAG_UNSIGNED    0x00U
#define PHON_OTA_BEGIN_FLAG_SIGNED      0x01U
#define PHON_OTA_BEGIN_UNSIGNED_BYTES   39U
#define PHON_OTA_BEGIN_SIGNED_BYTES     103U

/* Confirmation tokens for state-altering flash/boot commands */
#define PHON_OTA_ROLLBACK_MAGIC_LE      0x214B4252UL /* "RBK!" */
#define PHON_MASKROM_DFU_MAGIC_LE       0x21554644UL /* "DFU!" */
#define PHON_SWITCH_BANK_MAGIC_LE       0x214B4E42UL /* "BNK!" */

/* h1000 jl_crypt(0xFFFF) & XIP-safe 0x00*32 rollback proof constants */
#define PHON_H1000_HDR_BYTES            32U
#define PHON_H1000_JL_CRYPT_KEY         0xFFFFU
#define PHON_H1000_ZEROED_DEC_EH        0xDFFFU
#define PHON_H1000_ZEROED_EXPECTED_CRC  0xAC87U

/* Tentative boot guard metadata constants (@ 0x1F3000) */
#define PHON_TENTATIVE_HDR_BYTES        32U
#define PHON_TENTATIVE_MAGIC            0x50485442UL /* "PHTB" */
#define PHON_TENTATIVE_TIMEOUT_MS       15000UL
#define PHON_TENTATIVE_CRC_COVER_BYTES  10U
#define PHON_TENTATIVE_STATE_ARMED      0xFFU
#define PHON_TENTATIVE_STATE_BOOTING    0xFEU
#define PHON_TENTATIVE_STATE_CONFIRMED  0x00U
#define PHON_TENTATIVE_STATE_ROLLED_BACK 0xF0U

/* 128-byte .phonota container header (all integer fields little-endian) */
typedef struct PHON_PACKED {
    uint8_t  magic[8];      /* +0x00: "PHONOTA\x01" */
    uint8_t  hw_id[8];      /* +0x08: target SoC ID (e.g. JL708N LE) */
    uint32_t fw_ver;        /* +0x10: (major << 16) | (minor << 8) | patch */
    uint32_t image_size;    /* +0x14: ciphertext payload size (<= 0x0F7000) */
    uint16_t ecrc;          /* +0x18: CRC-16/XMODEM of ciphertext payload */
    uint16_t ed;            /* +0x1A: CRC-16/XMODEM of decrypted plaintext bank */
    uint16_t chip_key;      /* +0x1C: flash cipher key (e.g. 0x3496) */
    uint16_t hdr_crc16;     /* +0x1E: CRC-16/XMODEM of bytes [0x00..0x1D] */
    uint8_t  sha256[32];    /* +0x20: SHA-256 digest of ciphertext payload */
    uint8_t  ecdsa_sig[64]; /* +0x40: NIST P-256 raw (r || s) big-endian */
} phon_ota_hdr_t;

PHON_STATIC_ASSERT(sizeof(phon_ota_hdr_t) == PHON_OTA_CONTAINER_HDR_BYTES,
                   "phon_ota_hdr_t must be 128 bytes");

/* 32-byte dual-bank boot header (h1000) */
typedef struct PHON_PACKED {
    uint16_t eh;      /* +0x00: CRC-16/XMODEM of bytes [0x02..0x1F] */
    uint16_t ed;      /* +0x02: CRC-16/XMODEM of decrypted bank payload */
    uint16_t ecrc;    /* +0x04: CRC-16/XMODEM of bank payload [bank+0x20..+el] */
    uint16_t seq;     /* +0x06: monotonic bank sequence (active_seq + 1) */
    uint32_t el;      /* +0x08: payload byte length (<= 0x0F7000) */
    uint8_t  pad[20]; /* +0x0C..0x1F: 0xFF padding */
} phon_h1000_hdr_t;

PHON_STATIC_ASSERT(sizeof(phon_h1000_hdr_t) == PHON_H1000_HDR_BYTES,
                   "phon_h1000_hdr_t must be 32 bytes");

/* 32-byte Tentative Boot Guard record in 4 KB NOR sector */
typedef struct PHON_PACKED {
    uint32_t magic;            /* +0x00: PHON_TENTATIVE_MAGIC ("PHTB") */
    uint32_t target_bank_base; /* +0x04: 0x00001000 or 0x000FB000 */
    uint16_t target_seq;       /* +0x08: expected h1000 sequence number */
    uint16_t header_crc16;     /* +0x0A: CRC-16/XMODEM of [0x00..0x09] */
    uint32_t timeout_ms;       /* +0x0C: 15000 ms confirmation window */
    uint8_t  state_bits;       /* +0x10: 1->0 monotonic NOR state byte */
    uint8_t  reserved[15];     /* +0x11..0x1F: 0xFF */
} phon_tentative_meta_t;

PHON_STATIC_ASSERT(sizeof(phon_tentative_meta_t) == PHON_TENTATIVE_HDR_BYTES,
                   "phon_tentative_meta_t must be 32 bytes");

#ifdef __cplusplus
}
#endif

#endif /* PHON_PROTO_OTA_WIRE_H */
