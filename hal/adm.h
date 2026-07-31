/*
 * Copyright (c) Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __QC_ADM_H__
#define __QC_ADM_H__

#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

struct adm_data;

struct adm_data *adm_init(void);
void adm_deinit(struct adm_data *handle);

int adm_register_output_stream(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id, uint32_t format);
int adm_register_input_stream(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id, uint32_t format);
int adm_deregister_stream(struct adm_data *handle, uint32_t stream_id);

int adm_request_focus(struct adm_data *handle, uint32_t stream_id);
int adm_request_focus_v2(struct adm_data *handle, uint32_t stream_id);
int adm_request_focus_v2_1(struct adm_data *handle, uint32_t stream_id, uint32_t flags, uint32_t dev_id);
int adm_abandon_focus(struct adm_data *handle, uint32_t stream_id);

int adm_set_config(struct adm_data *handle, uint32_t stream_id, uint32_t config_type, void *config_ptr);
int adm_is_noirq_avail(struct adm_data *handle, uint32_t card, uint32_t device, uint32_t flags);
int adm_on_routing_change(struct adm_data *handle, uint32_t stream_id);

#ifdef __cplusplus
}
#endif

#endif /* __QC_ADM_H__ */
