/*
 * Phon Wire Protocol — C++20 Verification Suite
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "phon/proto/protocol.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>

// Compile-time layout assertions in C++20
static_assert(sizeof(phon_smart_anc_cfg_wire_t) == PHON_SMART_ANC_CFG_WIRE_BYTES);
static_assert(sizeof(phon_smart_anc_telem_wire_t) == PHON_SMART_ANC_TELEM_WIRE_BYTES);
static_assert(sizeof(phon_fit_calib_cmd_wire_t) == PHON_FIT_CALIB_CMD_WIRE_BYTES);
static_assert(sizeof(phon_fit_calib_rsp_wire_t) == PHON_FIT_CALIB_RSP_WIRE_BYTES);
static_assert(sizeof(phon_ota_hdr_t) == PHON_OTA_CONTAINER_HDR_BYTES);
static_assert(sizeof(phon_h1000_hdr_t) == PHON_H1000_HDR_BYTES);
static_assert(sizeof(phon_tentative_meta_t) == PHON_TENTATIVE_HDR_BYTES);
static_assert(sizeof(phon_crash_record_t) == PHON_CRASH_RECORD_BYTES);
static_assert(sizeof(phon_beacon_mfg_payload_t) == PHON_BEACON_MFG_PAYLOAD_BYTES);
static_assert(sizeof(phon_beacon_ad_t) == PHON_BEACON_AD_BYTES);
static_assert(sizeof(phon_device_state_snapshot_t) == PHON_DEVICE_STATE_WIRE_BYTES);
static_assert(sizeof(phon_auracast_source_entry_t) == PHON_AURACAST_SOURCE_WIRE_BYTES);
static_assert(sizeof(phon_cue_config_wire_t) == PHON_CUE_CONFIG_WIRE_BYTES);
static_assert(sizeof(phon_capabilities_wire_t) == PHON_CAPABILITIES_WIRE_BYTES);

static_assert(offsetof(phon_ota_hdr_t, ecdsa_sig) == 64);
static_assert(offsetof(phon_crash_record_t, reti) == 80);
static_assert(offsetof(phon_beacon_ad_t, payload) == 4);

static_assert(PHON_GATT_MAX_PAYLOAD == 503U);
static_assert(PHON_GATT_MAX_FRAME_SIZE == 512U);
static_assert(std::string_view(PHON_GATT_SVC_UUID_STR) == "50484F4E-5334-3000-0001-000000000000");
static_assert(std::string_view(PHON_GATT_CMD_UUID_STR) == "50484F4E-5334-3000-0002-000000000000");
static_assert(std::string_view(PHON_GATT_TELEM_UUID_STR) == "50484F4E-5334-3000-0003-000000000000");
static_assert(std::string_view(PHON_GATT_OTA_UUID_STR) == "50484F4E-5334-3000-0004-000000000000");

int main()
{
    constexpr std::array<uint8_t, 9> vec = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    if (phon_crc16_ccitt(vec.data(), vec.size()) != 0x29B1U) {
        std::fprintf(stderr, "CRC16-CCITT mismatch\n");
        return 1;
    }
    if (phon_crc16_xmodem(vec.data(), vec.size()) != 0x31C3U) {
        std::fprintf(stderr, "CRC16-XMODEM mismatch\n");
        return 1;
    }

    constexpr std::array<uint8_t, 16> svc_le = {PHON_UUID128_LE(PHON_GATT_SVC_SHORT_ID)};
    if (svc_le[6] != 0x01U || svc_le[7] != 0x00U || svc_le[8] != 0x00U ||
        svc_le[9] != 0x30U || svc_le[12] != 0x4EU || svc_le[15] != 0x50U) {
        std::fprintf(stderr, "PHON_UUID128_LE mismatch\n");
        return 1;
    }

    phon_ota_hdr_t ota{};
    constexpr std::array<uint8_t, 8> magic = PHON_OTA_MAGIC_INIT;
    for (size_t i = 0; i < magic.size(); ++i) {
        ota.magic[i] = magic[i];
    }
    ota.image_size = 4096U;
    ota.chip_key = PHON_OTA_CHIP_KEY_DEFAULT;
    ota.hdr_crc16 = phon_crc16_xmodem(reinterpret_cast<const uint8_t*>(&ota), PHON_OTA_HDR_CRC_COVER_BYTES);
    if (ota.hdr_crc16 != phon_crc16_xmodem(reinterpret_cast<const uint8_t*>(&ota), 30U)) {
        std::fprintf(stderr, "OTA header CRC mismatch\n");
        return 1;
    }

    phon_crash_record_t crash{};
    crash.magic = PHON_CRASH_MAGIC;
    crash.version = PHON_CRASH_RECORD_VERSION;
    crash.active_bank_base = 0x00001000U;
    crash.uptime_ms = 12345U;
    crash.crc16 = phon_crc16_xmodem(
        reinterpret_cast<const uint8_t*>(&crash) + PHON_CRASH_CRC_OFFSET,
        PHON_CRASH_CRC_COVER_BYTES);
    if (crash.crc16 != phon_crc16_xmodem(reinterpret_cast<const uint8_t*>(&crash) + 8U, 120U)) {
        std::fprintf(stderr, "Crash record CRC mismatch\n");
        return 1;
    }

    std::printf("phon-proto C++20 verification passed\n");
    return 0;
}
