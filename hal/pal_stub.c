/*
 * Copyright (C) 2026 The Android Open Source Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * PAL (Platform Audio Layer) stub client library
 * Used for legacy 4.19 Audio HAL compatibility with 5.15 Codec2 audio blobs.
 */

#define LOG_TAG "pal_stub"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <log/log.h>

typedef void* pal_stream_handle_t;
typedef int32_t pal_param_id_t;

int pal_init(void) {
    ALOGI("%s: PAL stub initialized for legacy 4.19 audio HAL", __func__);
    return 0;
}

int pal_deinit(void) {
    ALOGI("%s: PAL stub deinitialized", __func__);
    return 0;
}

int pal_stream_open(void *config, uint32_t no_of_devices, void *devices,
                    uint32_t no_of_modifiers, void *modifiers,
                    void *cb, uint64_t cookie, pal_stream_handle_t *stream_handle) {
    ALOGD("%s: stub called", __func__);
    if (stream_handle) {
        *stream_handle = (pal_stream_handle_t)0x12345678;
    }
    return 0;
}

int pal_stream_close(pal_stream_handle_t stream_handle) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_start(pal_stream_handle_t stream_handle) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_stop(pal_stream_handle_t stream_handle) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_read(pal_stream_handle_t stream_handle, void *buf) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_write(pal_stream_handle_t stream_handle, void *buf) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_flush(pal_stream_handle_t stream_handle) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_drain(pal_stream_handle_t stream_handle, int type) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_suspend(pal_stream_handle_t stream_handle) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_set_buffer_size(pal_stream_handle_t stream_handle, void *in_buf, void *out_buf) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_set_param(pal_stream_handle_t stream_handle, pal_param_id_t param_id, void *param_payload) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_get_param(pal_param_id_t param_id, void **param_payload, size_t *payload_size, void *query_param) {
    ALOGD("%s: stub called", __func__);
    return 0;
}

int pal_stream_get_tags_with_module_info(pal_stream_handle_t stream_handle, size_t *size, uint8_t *payload) {
    ALOGD("%s: stub called", __func__);
    return 0;
}
