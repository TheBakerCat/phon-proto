/*
 * Phon Wire Protocol — C11 Verification Suite
 *
 * Copyright (c) 2026 Oleg Mishlanov
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "phon/proto/protocol.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASSERT_TRUE(expr)                                                          \
    do {                                                                           \
        if (!(expr)) {                                                             \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);        \
            exit(EXIT_FAILURE);                                                    \
        }                                                                          \
    } while (0)

static void format_uuid128_from_le(const uint8_t le[16], char out[37])
{
    snprintf(
        out, 37,
        "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
        le[15], le[14], le[13], le[12],
        le[11], le[10],
        le[9],  le[8],
        le[7],  le[6],
        le[5],  le[4],  le[3],  le[2],  le[1],  le[0]);
}

static void test_struct_layouts(void)
{
    ASSERT_TRUE(sizeof(phon_smart_anc_cfg_wire_t) == 24U);
    ASSERT_TRUE(offsetof(phon_smart_anc_cfg_wire_t, manual_ff_q14) == 1U);
    ASSERT_TRUE(offsetof(phon_smart_anc_cfg_wire_t, hum_interval_ms) == 13U);
    ASSERT_TRUE(offsetof(phon_smart_anc_cfg_wire_t, trans_gain_q14) == 18U);
    ASSERT_TRUE(offsetof(phon_smart_anc_cfg_wire_t, speak_duck_pct) == 23U);

    ASSERT_TRUE(sizeof(phon_smart_anc_telem_wire_t) == 24U);
    ASSERT_TRUE(offsetof(phon_smart_anc_telem_wire_t, hum_freq_hz) == 8U);
    ASSERT_TRUE(offsetof(phon_smart_anc_telem_wire_t, state_flags) == 11U);
    ASSERT_TRUE(offsetof(phon_smart_anc_telem_wire_t, leak_l_db_x10) == 14U);
    ASSERT_TRUE(offsetof(phon_smart_anc_telem_wire_t, dma_frames) == 20U);

    ASSERT_TRUE(sizeof(phon_fit_calib_cmd_wire_t) == 4U);
    ASSERT_TRUE(sizeof(phon_fit_calib_rsp_wire_t) == 12U);
    ASSERT_TRUE(offsetof(phon_fit_calib_rsp_wire_t, leak_l_db_x10) == 6U);
    ASSERT_TRUE(offsetof(phon_fit_calib_rsp_wire_t, comp_r_db_x10) == 11U);

    ASSERT_TRUE(sizeof(phon_ota_hdr_t) == 128U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, hw_id) == 8U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, fw_ver) == 16U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, image_size) == 20U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, ecrc) == 24U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, ed) == 26U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, chip_key) == 28U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, hdr_crc16) == 30U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, sha256) == 32U);
    ASSERT_TRUE(offsetof(phon_ota_hdr_t, ecdsa_sig) == 64U);

    ASSERT_TRUE(sizeof(phon_h1000_hdr_t) == 32U);
    ASSERT_TRUE(offsetof(phon_h1000_hdr_t, el) == 8U);
    ASSERT_TRUE(offsetof(phon_h1000_hdr_t, pad) == 12U);

    ASSERT_TRUE(sizeof(phon_tentative_meta_t) == 32U);
    ASSERT_TRUE(offsetof(phon_tentative_meta_t, target_bank_base) == 4U);
    ASSERT_TRUE(offsetof(phon_tentative_meta_t, header_crc16) == 10U);
    ASSERT_TRUE(offsetof(phon_tentative_meta_t, state_bits) == 16U);

    ASSERT_TRUE(sizeof(phon_crash_record_t) == 128U);
    ASSERT_TRUE(offsetof(phon_crash_record_t, active_bank_base) == 8U);
    ASSERT_TRUE(offsetof(phon_crash_record_t, regs) == 16U);
    ASSERT_TRUE(offsetof(phon_crash_record_t, reti) == 80U);
    ASSERT_TRUE(offsetof(phon_crash_record_t, last_log) == 92U);

    ASSERT_TRUE(sizeof(phon_beacon_mfg_payload_t) == 9U);
    ASSERT_TRUE(offsetof(phon_beacon_mfg_payload_t, model_id) == 1U);
    ASSERT_TRUE(offsetof(phon_beacon_mfg_payload_t, flags) == 4U);
    ASSERT_TRUE(offsetof(phon_beacon_mfg_payload_t, battery_pct) == 5U);
    ASSERT_TRUE(offsetof(phon_beacon_mfg_payload_t, feature_hint_lo16) == 6U);

    ASSERT_TRUE(sizeof(phon_beacon_ad_t) == 13U);
    ASSERT_TRUE(offsetof(phon_beacon_ad_t, mfg_id) == 2U);
    ASSERT_TRUE(offsetof(phon_beacon_ad_t, payload) == 4U);

    ASSERT_TRUE(sizeof(phon_device_state_snapshot_t) == 24U);
    ASSERT_TRUE(offsetof(phon_device_state_snapshot_t, battery_mv) == 5U);
    ASSERT_TRUE(offsetof(phon_device_state_snapshot_t, sample_rate_hz) == 10U);
    ASSERT_TRUE(offsetof(phon_device_state_snapshot_t, auracast_broadcast_id) == 20U);

    ASSERT_TRUE(sizeof(phon_auracast_source_entry_t) == 32U);
    ASSERT_TRUE(offsetof(phon_auracast_source_entry_t, broadcast_name) == 6U);

    ASSERT_TRUE(sizeof(phon_cue_config_wire_t) == 6U);
    ASSERT_TRUE(offsetof(phon_cue_config_wire_t, enabled_mask) == 2U);

    ASSERT_TRUE(sizeof(phon_capabilities_wire_t) == 16U);
    ASSERT_TRUE(offsetof(phon_capabilities_wire_t, feature_flags) == 8U);
}

static void test_uuids_and_names(void)
{
    const uint8_t svc_le[16]   = { PHON_UUID128_LE(PHON_GATT_SVC_SHORT_ID) };
    const uint8_t cmd_le[16]   = { PHON_UUID128_LE(PHON_GATT_CMD_SHORT_ID) };
    const uint8_t telem_le[16] = { PHON_UUID128_LE(PHON_GATT_TELEM_SHORT_ID) };
    const uint8_t ota_le[16]   = { PHON_UUID128_LE(PHON_GATT_OTA_SHORT_ID) };
    const uint8_t custom_le[16] = { PHON_UUID128_LE(0x1234U) };

    char str[37];
    format_uuid128_from_le(svc_le, str);
    ASSERT_TRUE(strcmp(str, PHON_GATT_SVC_UUID_STR) == 0);
    ASSERT_TRUE(strcmp(str, "50484F4E-5334-3000-0001-000000000000") == 0);

    format_uuid128_from_le(cmd_le, str);
    ASSERT_TRUE(strcmp(str, PHON_GATT_CMD_UUID_STR) == 0);
    ASSERT_TRUE(strcmp(str, "50484F4E-5334-3000-0002-000000000000") == 0);

    format_uuid128_from_le(telem_le, str);
    ASSERT_TRUE(strcmp(str, PHON_GATT_TELEM_UUID_STR) == 0);
    ASSERT_TRUE(strcmp(str, "50484F4E-5334-3000-0003-000000000000") == 0);

    format_uuid128_from_le(ota_le, str);
    ASSERT_TRUE(strcmp(str, PHON_GATT_OTA_UUID_STR) == 0);
    ASSERT_TRUE(strcmp(str, "50484F4E-5334-3000-0004-000000000000") == 0);

    format_uuid128_from_le(custom_le, str);
    ASSERT_TRUE(strcmp(str, "50484F4E-5334-3000-1234-000000000000") == 0);

    ASSERT_TRUE(strcmp(PHON_BLE_NAME_DEFAULT, "Phon") == 0);
    ASSERT_TRUE(strcmp(PHON_BLE_NAME_LE_DEFAULT, "Phon LE") == 0);
    ASSERT_TRUE(strcmp(PHON_BLE_NAME_CLASSIC, "Phon-S40") == 0);
    ASSERT_TRUE(strcmp(PHON_BLE_NAME_LE, "Phon-S40 LE") == 0);
}

static void test_crc16_and_wire_helpers(void)
{
    static const uint8_t vec[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

    ASSERT_TRUE(phon_crc16_ccitt(vec, sizeof(vec)) == 0x29B1U);
    ASSERT_TRUE(phon_crc16_xmodem(vec, sizeof(vec)) == 0x31C3U);

    uint16_t streaming = phon_crc16_xmodem_update(0x0000U, vec, 4U);
    streaming = phon_crc16_xmodem_update(streaming, vec + 4U, 5U);
    ASSERT_TRUE(streaming == 0x31C3U);

    ASSERT_TRUE(phon_crc16_ccitt(NULL, 0U) == 0xFFFFU);
    ASSERT_TRUE(phon_crc16_xmodem(NULL, 0U) == 0x0000U);

    uint8_t frame[9];
    frame[0] = PHON_FRAME_MAGIC_0;
    frame[1] = PHON_FRAME_MAGIC_1;
    frame[2] = PHON_PROTO_VER;
    frame[3] = 0x01U;
    frame[4] = (uint8_t)PHON_OP_GET_DEVICE_STATE;
    phon_wire_wr_le16(&frame[5], 0U);
    uint16_t crc = phon_crc16_ccitt(frame, PHON_GATT_HEADER_SIZE);
    phon_wire_wr_le16(&frame[7], crc);
    ASSERT_TRUE(phon_wire_rd_le16(&frame[7]) == crc);

    uint8_t buf32[4];
    phon_wire_wr_le32(buf32, 0x12345678UL);
    ASSERT_TRUE(buf32[0] == 0x78U && buf32[1] == 0x56U && buf32[2] == 0x34U && buf32[3] == 0x12U);
    ASSERT_TRUE(phon_wire_rd_le32(buf32) == 0x12345678UL);
}

static void test_constants_and_enums(void)
{
    ASSERT_TRUE(PHON_GATT_MAX_PAYLOAD == 503U);
    ASSERT_TRUE(PHON_GATT_MAX_FRAME_SIZE == 512U);
    ASSERT_TRUE(PHON_RSP_FLAG == 0x80U);
    ASSERT_TRUE(PHON_EVT_NOTIFY == 0x7FU);
    ASSERT_TRUE(PHON_OTA_WINDOW_BYTES == 4096U);
    ASSERT_TRUE(PHON_OTA_MAX_CHUNK_BYTES == 508U);
    ASSERT_TRUE(PHON_OTA_ABORT_MARKER == 0xABU);
    ASSERT_TRUE(PHON_OTA_ROLLBACK_MAGIC_LE == 0x214B4252UL);
    ASSERT_TRUE(PHON_MASKROM_DFU_MAGIC_LE == 0x21554644UL);
    ASSERT_TRUE(PHON_SWITCH_BANK_MAGIC_LE == 0x214B4E42UL);
    ASSERT_TRUE(PHON_TENTATIVE_MAGIC == 0x50485442UL);
    ASSERT_TRUE(PHON_CRASH_MAGIC == 0x50484F4EUL);
    ASSERT_TRUE(PHON_BEACON_MFG_ID == 0x464FU);
    ASSERT_TRUE(PHON_BEACON_VER == 1U);
    ASSERT_TRUE(PHON_BEACON_MODEL_GENERIC == 0x0000U);
    ASSERT_TRUE(PHON_BEACON_MODEL_S40 == 0x0040U);
    ASSERT_TRUE(PHON_MODEL_ID_GENERIC == 0x0100U);
    ASSERT_TRUE(PHON_MODEL_ID_S40 == 18U);
    ASSERT_TRUE(PHON_MODEL_ID_GENERIC != PHON_MODEL_ID_S40);
    ASSERT_TRUE(PHON_SUPPORTED_CODECS_STANDARD == 0x7FU);
    ASSERT_TRUE(PHON_S40_SUPPORTED_CODECS == PHON_SUPPORTED_CODECS_STANDARD);
    ASSERT_TRUE(PHON_FEATURE_FLAGS_STANDARD == PHON_S40_FEATURE_FLAGS);

    ASSERT_TRUE(PHON_GATT_STATUS_OK == 0x00);
    ASSERT_TRUE(PHON_GATT_STATUS_PENDING == 0x0A);
    ASSERT_TRUE(PHON_OP_GET_DEVICE_STATE == 0x01);
    ASSERT_TRUE(PHON_OP_DEVICE_NAME == 0x06);
    ASSERT_TRUE(PHON_OP_GET_BUILD_INFO == 0x07);
    ASSERT_TRUE(PHON_OP_SWITCH_BANK == 0x37);
    ASSERT_TRUE(PHON_OP_READ_DEVICE_LOGS == 0x38);
    ASSERT_TRUE(PHON_DEVICE_NAME_MAX_BYTES == 28U);
    ASSERT_TRUE((PHON_S40_FEATURE_FLAGS & PHON_CAP_FEAT_DEVICE_RENAME) != 0ULL);
    ASSERT_TRUE((PHON_S40_FEATURE_FLAGS & PHON_CAP_FEAT_BUILD_INFO) != 0ULL);
    ASSERT_TRUE((PHON_S40_FEATURE_FLAGS & PHON_CAP_FEAT_BANK_SWITCH) != 0ULL);
    ASSERT_TRUE((PHON_S40_FEATURE_FLAGS & PHON_CAP_FEAT_DEVICE_LOGS) != 0ULL);
    ASSERT_TRUE(PHON_OP_GET_CUE_CONFIG == 0x43);
    ASSERT_TRUE(PHON_EVT_GESTURE_DETECTED == 0x01);
    ASSERT_TRUE(PHON_EVT_MULTIPOINT_CHANGED == 0x09);
}

int main(void)
{
    test_struct_layouts();
    test_uuids_and_names();
    test_crc16_and_wire_helpers();
    test_constants_and_enums();
    printf("phon-proto C11 verification passed\n");
    return EXIT_SUCCESS;
}
