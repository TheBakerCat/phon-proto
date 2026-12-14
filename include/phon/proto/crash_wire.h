/*
 * Phon Wire Protocol — Append-Only Crash Dump Wire Specification
 * Pure C11 / C++20 header (zero firmware-internal dependencies).
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PHON_PROTO_CRASH_WIRE_H
#define PHON_PROTO_CRASH_WIRE_H

#include <stdint.h>
#include "phon/proto/smart_anc_wire.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PHON_CRASH_MAGIC             0x50484F4EUL /* "PHON" */
#define PHON_CRASH_RECORD_VERSION    1U
#define PHON_CRASH_RECORD_BYTES      128U
#define PHON_CRASH_SLOTS_PER_SECTOR  32U          /* 4096 / 128 */
#define PHON_CRASH_CRC_OFFSET        8U
#define PHON_CRASH_CRC_COVER_BYTES   (PHON_CRASH_RECORD_BYTES - PHON_CRASH_CRC_OFFSET)
#define PHON_CRASH_LAST_LOG_BYTES    36U

/* Sub-commands for PHON_OP_READ_CRASH_DUMP (0x35) with 1-byte payload */
#define PHON_CRASH_CMD_CLEAR         0x01U
#define PHON_CRASH_CMD_MARK_READ     0x02U

typedef struct PHON_PACKED {
    uint32_t magic;            /* +0x00: PHON_CRASH_MAGIC ("PHON") */
    uint16_t version;          /* +0x04: PHON_CRASH_RECORD_VERSION (1) */
    uint16_t crc16;            /* +0x06: CRC-16/XMODEM over bytes [0x08..0x7F] */
    uint32_t active_bank_base; /* +0x08: 0x00001000 or 0x000FB000 */
    uint32_t uptime_ms;        /* +0x0C: milliseconds since boot */
    uint32_t regs[16];         /* +0x10..0x4F: R0..R15 */
    uint32_t reti;             /* +0x50: faulting PC (RETI) */
    uint32_t rets;             /* +0x54: leaf return address (RETS) */
    uint32_t psr;              /* +0x58: processor status / ICFG */
    char     last_log[PHON_CRASH_LAST_LOG_BYTES]; /* +0x5C..0x7F: recent log tail NUL-terminated */
} phon_crash_record_t;

PHON_STATIC_ASSERT(sizeof(phon_crash_record_t) == PHON_CRASH_RECORD_BYTES,
                   "phon_crash_record_t must be 128 bytes");

#ifdef __cplusplus
}
#endif

#endif /* PHON_PROTO_CRASH_WIRE_H */
