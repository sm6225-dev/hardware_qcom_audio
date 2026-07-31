/*
 * Copyright (c) Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#define LOG_TAG "qc_adm"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <log/log.h>
#include <cutils/properties.h>

#include "adm.h"

struct adm_stream_node {
    uint32_t stream_id;
    uint32_t flags;
    uint32_t dev_id;
    uint32_t format;
    bool is_input;
    bool focus_requested;
    struct adm_stream_node *next;
};

struct adm_data {
    pthread_mutex_t lock;
    pthread_cond_t cond;
    bool noadm;
    bool debug_logs;
    bool traces;
    bool noperf;
    uint32_t buffering_ms;
    uint32_t phase_shift_ms;
    uint32_t drain_msec;
    bool noirq_checked;
    bool noirq_supported;
    struct adm_stream_node *out_streams;
    struct adm_stream_node *in_streams;
};

struct adm_data *adm_init(void)
{
    struct adm_data *handle;

    handle = (struct adm_data *)calloc(1, sizeof(struct adm_data));
    if (!handle) {
        ALOGE("%s: Memory allocation failed for audio data manager!", __func__);
        return NULL;
    }

    pthread_mutex_init(&handle->lock, NULL);
    pthread_cond_init(&handle->cond, NULL);

    handle->noadm = property_get_bool("vendor.audio.adm.debug.noadm", false);
    handle->debug_logs = property_get_bool("vendor.audio.adm.enable.debug.logs", false);
    handle->traces = property_get_bool("vendor.audio.adm.enable.traces", false);
    handle->noperf = property_get_bool("vendor.audio.adm.debug.noperf", false);

    handle->buffering_ms = property_get_int32("vendor.audio.adm.buffering.ms", 0);
    handle->phase_shift_ms = property_get_int32("vendor.audio.adm.phaseshift.ms", 0);
    handle->drain_msec = property_get_int32("vendor.audio.adm.playback.drain.msec", 0);

    ALOGI("ADM library v2.7 loaded (native 64/32-bit build)");
    return handle;
}

void adm_deinit(struct adm_data *handle)
{
    struct adm_stream_node *curr, *tmp;

    if (!handle)
        return;

    pthread_mutex_lock(&handle->lock);

    curr = handle->out_streams;
    while (curr) {
        tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    handle->out_streams = NULL;

    curr = handle->in_streams;
    while (curr) {
        tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    handle->in_streams = NULL;

    pthread_mutex_unlock(&handle->lock);
    pthread_mutex_destroy(&handle->lock);
    pthread_cond_destroy(&handle->cond);
    free(handle);
}

int adm_register_output_stream(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id, uint32_t format)
{
    struct adm_stream_node *node;

    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);

    node = (struct adm_stream_node *)calloc(1, sizeof(struct adm_stream_node));
    if (!node) {
        pthread_mutex_unlock(&handle->lock);
        return -ENOMEM;
    }

    node->stream_id = stream_id;
    node->flags = flags;
    node->dev_id = dev_id;
    node->format = format;
    node->is_input = false;

    node->next = handle->out_streams;
    handle->out_streams = node;

    if (handle->debug_logs)
        ALOGD("%s: output stream (%d) registered", __func__, stream_id);

    pthread_mutex_unlock(&handle->lock);
    return 0;
}

int adm_register_input_stream(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id, uint32_t format)
{
    struct adm_stream_node *node;

    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);

    node = (struct adm_stream_node *)calloc(1, sizeof(struct adm_stream_node));
    if (!node) {
        pthread_mutex_unlock(&handle->lock);
        return -ENOMEM;
    }

    node->stream_id = stream_id;
    node->flags = flags;
    node->dev_id = dev_id;
    node->format = format;
    node->is_input = true;

    node->next = handle->in_streams;
    handle->in_streams = node;

    if (handle->debug_logs)
        ALOGD("%s: input stream (%d) registered", __func__, stream_id);

    pthread_mutex_unlock(&handle->lock);
    return 0;
}

int adm_deregister_stream(struct adm_data *handle, uint32_t stream_id)
{
    struct adm_stream_node *curr, *prev;

    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);

    /* Search output streams */
    prev = NULL;
    curr = handle->out_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            if (prev)
                prev->next = curr->next;
            else
                handle->out_streams = curr->next;
            free(curr);
            if (handle->debug_logs)
                ALOGD("%s: output stream (%d) de-registered", __func__, stream_id);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        prev = curr;
        curr = curr->next;
    }

    /* Search input streams */
    prev = NULL;
    curr = handle->in_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            if (prev)
                prev->next = curr->next;
            else
                handle->in_streams = curr->next;
            free(curr);
            if (handle->debug_logs)
                ALOGD("%s: input stream (%d) de-registered", __func__, stream_id);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        prev = curr;
        curr = curr->next;
    }

    pthread_mutex_unlock(&handle->lock);
    return -ENOENT;
}

int adm_request_focus(struct adm_data *handle, uint32_t stream_id)
{
    return adm_request_focus_v2_1(handle, stream_id, 0, 0);
}

int adm_request_focus_v2(struct adm_data *handle, uint32_t stream_id)
{
    return adm_request_focus_v2_1(handle, stream_id, 0, 0);
}

int adm_request_focus_v2_1(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id)
{
    struct adm_stream_node *curr;

    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);

    curr = handle->out_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            curr->focus_requested = true;
            if (handle->debug_logs)
                ALOGD("%s: focus requested for output stream %d", __func__, stream_id);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        curr = curr->next;
    }

    curr = handle->in_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            curr->focus_requested = true;
            if (handle->debug_logs)
                ALOGD("%s: focus requested for input stream %d", __func__, stream_id);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&handle->lock);
    return 0;
}

int adm_abandon_focus(struct adm_data *handle, uint32_t stream_id)
{
    struct adm_stream_node *curr;

    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);

    curr = handle->out_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            curr->focus_requested = false;
            pthread_cond_signal(&handle->cond);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        curr = curr->next;
    }

    curr = handle->in_streams;
    while (curr) {
        if (curr->stream_id == stream_id) {
            curr->focus_requested = false;
            pthread_cond_signal(&handle->cond);
            pthread_mutex_unlock(&handle->lock);
            return 0;
        }
        curr = curr->next;
    }

    pthread_mutex_unlock(&handle->lock);
    return 0;
}

int adm_set_config(struct adm_data *handle, uint32_t stream_id, uint32_t config_type, void *config_ptr)
{
    if (!handle)
        return -EINVAL;

    return 0;
}

int adm_is_noirq_avail(struct adm_data *handle, uint32_t card, uint32_t device, uint32_t flags)
{
    FILE *fp;
    char line[256];
    bool found = false;

    if (!handle)
        return 0;

    pthread_mutex_lock(&handle->lock);

    if (handle->noirq_checked) {
        bool res = handle->noirq_supported;
        pthread_mutex_unlock(&handle->lock);
        return res ? 1 : 0;
    }

    fp = fopen("/proc/asound/pcm", "r");
    if (!fp) {
        if (handle->debug_logs)
            ALOGE("%s: failed to open /proc/asound/pcm", __func__);
        handle->noirq_checked = true;
        handle->noirq_supported = false;
        pthread_mutex_unlock(&handle->lock);
        return 0;
    }

    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "noirq") || strstr(line, "NOIRQ")) {
            found = true;
            break;
        }
    }
    fclose(fp);

    handle->noirq_checked = true;
    handle->noirq_supported = found;

    pthread_mutex_unlock(&handle->lock);
    return found ? 1 : 0;
}

int adm_on_routing_change(struct adm_data *handle, uint32_t stream_id)
{
    if (!handle)
        return -EINVAL;

    pthread_mutex_lock(&handle->lock);
    pthread_cond_broadcast(&handle->cond);
    pthread_mutex_unlock(&handle->lock);
    return 0;
}
