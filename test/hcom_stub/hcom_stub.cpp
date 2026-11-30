/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.

 * ubs-mem is licensed under the Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *      http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 */
#include "hcom_service_c.h"

#include <cerrno>

// Linkable seams for mockcpp, not a transport implementation.
// Unstubbed operations must never report success.

int ubs_hcom_mem_allocator_create(ubs_hcom_memory_allocator_type t, ubs_hcom_memory_allocator_options *options,
                                  ubs_hcom_memory_allocator *allocator)
{
    return -ENOSYS;
}

int ubs_hcom_mem_allocator_destroy(ubs_hcom_memory_allocator allocator)
{
    return -ENOSYS;
}

int ubs_hcom_mem_allocator_set_mr_key(ubs_hcom_memory_allocator allocator, uint64_t mrKey)
{
    return -ENOSYS;
}

void ubs_hcom_set_log_handler(ubs_hcom_log_handler h) {}

int ubs_hcom_service_create(ubs_hcom_service_type t, const char *name, ubs_hcom_service_options options,
                            ubs_hcom_service *service)
{
    return -ENOSYS;
}

int ubs_hcom_service_bind(ubs_hcom_service service, const char *listenerUrl, ubs_hcom_service_channel_handler h)
{
    return -ENOSYS;
}

int ubs_hcom_service_start(ubs_hcom_service service)
{
    return -ENOSYS;
}

int ubs_hcom_service_destroy(ubs_hcom_service service, const char *name)
{
    return -ENOSYS;
}

int ubs_hcom_service_connect(ubs_hcom_service service, const char *serverUrl, ubs_hcom_channel *channel,
                             ubs_hcom_service_connect_options options)
{
    return -ENOSYS;
}

int ubs_hcom_service_disconnect(ubs_hcom_service service, ubs_hcom_channel channel)
{
    return -ENOSYS;
}

int ubs_hcom_service_get_memory_region_info(ubs_hcom_memory_region mr, ubs_hcom_mr_info *info)
{
    return -ENOSYS;
}

int ubs_hcom_service_register_assign_memory_region(ubs_hcom_service service, uintptr_t address, uint64_t size,
                                                   ubs_hcom_memory_region *mr)
{
    return -ENOSYS;
}

int ubs_hcom_service_destroy_memory_region(ubs_hcom_service service, ubs_hcom_memory_region mr)
{
    return -ENOSYS;
}

void ubs_hcom_service_register_broken_handler(ubs_hcom_service service, ubs_hcom_service_channel_handler h,
                                              ubs_hcom_service_channel_policy policy, uint64_t usrCtx)
{
}

void ubs_hcom_service_register_handler(ubs_hcom_service service, ubs_hcom_service_handler_type t,
                                       ubs_hcom_service_request_handler h, uint64_t usrCtx)
{
}

void ubs_hcom_service_set_lbpolicy(ubs_hcom_service service, ubs_hcom_service_lb_policy lbPolicy) {}

void ubs_hcom_service_set_tls_opt(ubs_hcom_service service, bool enableTls, ubs_hcom_service_tls_version version,
                                  ubs_hcom_service_cipher_suite cipherSuite, ubs_hcom_tls_get_cert_cb certCb,
                                  ubs_hcom_tls_get_pk_cb priKeyCb, ubs_hcom_tls_get_ca_cb caCb,
                                  ubs_hcom_psk_use_session_cb pskUseCb, ubs_hcom_psk_find_session_cb pskFindCb)
{
}

void ubs_hcom_service_set_ipmask(ubs_hcom_service service, const char *ipMask) {}

void ubs_hcom_service_set_sq_size(ubs_hcom_service service, uint32_t sqSize) {}

void ubs_hcom_service_set_rq_size(ubs_hcom_service service, uint32_t rqSize) {}

void ubs_hcom_service_set_prepost_size(ubs_hcom_service service, uint32_t prePostSize) {}

void ubs_hcom_service_set_max_connection_cnt(ubs_hcom_service service, uint32_t maxConnCount) {}

void ubs_hcom_service_set_heartbeat_opt(ubs_hcom_service service, uint16_t idleSec, uint16_t probeTimes,
                                        uint16_t intervalSec)
{
}

void ubs_hcom_service_set_max_send_recv_data_cnt(ubs_hcom_service service, uint32_t maxSendRecvDataCount) {}

void ubs_hcom_service_set_ctx_store_capacity(ubs_hcom_service service, uint32_t ctxStoreCapacity) {}

void ubs_hcom_channel_refer(ubs_hcom_channel channel) {}

void ubs_hcom_channel_derefer(ubs_hcom_channel channel) {}

int ubs_hcom_channel_call(ubs_hcom_channel channel, ubs_hcom_channel_request req, ubs_hcom_channel_response *rsp,
                          ubs_hcom_channel_callback *cb)
{
    return -ENOSYS;
}

int ubs_hcom_channel_reply(ubs_hcom_channel channel, ubs_hcom_channel_request req, ubs_hcom_channel_reply_context ctx,
                           ubs_hcom_channel_callback *cb)
{
    return -ENOSYS;
}

void ubs_hcom_channel_set_timeout(ubs_hcom_channel channel, int16_t oneSideTimeout, int16_t twoSideTimeout) {}

uint64_t ubs_hcom_channel_get_id(ubs_hcom_channel channel)
{
    return 0;
}

int ubs_hcom_channel_get_remote_uds_id_info(ubs_hcom_channel channel, ubs_hcom_uds_id_info *idInfo)
{
    return -ENOSYS;
}

int ubs_hcom_context_get_rspctx(ubs_hcom_service_context context, ubs_hcom_channel_reply_context *rspCtx)
{
    return -ENOSYS;
}

int ubs_hcom_context_get_channel(ubs_hcom_service_context context, ubs_hcom_channel *channel)
{
    return -ENOSYS;
}

int ubs_hcom_context_get_result(ubs_hcom_service_context context, int *result)
{
    if (result != nullptr) {
        *result = -ENOSYS;
    }
    return -ENOSYS;
}

void *ubs_hcom_context_get_data(ubs_hcom_service_context context)
{
    return nullptr;
}

uint32_t ubs_hcom_context_get_datalen(ubs_hcom_service_context context)
{
    return 0;
}
