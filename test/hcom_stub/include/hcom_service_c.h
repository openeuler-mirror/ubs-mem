/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.

 * ubs-hcom is licensed under the Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *      http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 */
#ifndef UBSM_TEST_HCOM_SERVICE_C_H
#define UBSM_TEST_HCOM_SERVICE_C_H

#ifndef DEBUG_MEM_UT
#error "The HCOM stub is only available to unit-test builds"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Test-only subset of the public C contract consumed by the communication adapter.
// This is not a replacement SDK. Production builds use the installed HCOM headers/library.
#ifdef __cplusplus
extern "C" {
#endif

typedef uintptr_t ubs_hcom_memory_region;

typedef enum {
    C_TIER_TIMES = 0,
    C_TIER_POWER = 1,
} ubs_hcom_memory_allocator_cache_tier_policy;

typedef enum {
    C_VERIFY_BY_NONE = 0,
    C_VERIFY_BY_DEFAULT = 1,
    C_VERIFY_BY_CUSTOM_FUNC = 2,
} ubs_hcom_peer_cert_verify_type;

typedef enum {
    C_DYNAMIC_SIZE = 0,
    C_DYNAMIC_SIZE_WITH_CACHE = 1,
} ubs_hcom_memory_allocator_type;

typedef struct {
    uint32_t pid;
    uint32_t uid;
    uint32_t gid;
} ubs_hcom_uds_id_info;

typedef void (*ubs_hcom_tls_keypass_erase)(char *keyPass, int len);

typedef int (*ubs_hcom_tls_cert_verify)(void *x509, const char *crlPath);

typedef int (*ubs_hcom_tls_get_cert_cb)(const char *name, char **certPath);

typedef int (*ubs_hcom_tls_get_pk_cb)(const char *name, char **priKeyPath, char **keyPass, int *keyPassLen,
                                      ubs_hcom_tls_keypass_erase *erase);

typedef int (*ubs_hcom_tls_get_ca_cb)(const char *name, char **caPath, char **crlPath,
                                      ubs_hcom_peer_cert_verify_type *verifyType, ubs_hcom_tls_cert_verify *verify);

typedef void (*ubs_hcom_log_handler)(int level, const char *msg);

typedef struct {
    uintptr_t address;
    uint64_t size;
    uint32_t minBlockSize;
    uint32_t bucketCount;
    uint16_t alignedAddress;
    uint16_t cacheTierCount;
    uint16_t cacheBlockCountPerTier;
    ubs_hcom_memory_allocator_cache_tier_policy cacheTierPolicy;
} ubs_hcom_memory_allocator_options;

typedef uintptr_t ubs_hcom_memory_allocator;

typedef uintptr_t ubs_hcom_service;

typedef uintptr_t ubs_hcom_channel;

typedef uintptr_t ubs_hcom_service_context;

typedef void (*ubs_hcom_channel_cb_func)(void *arg, ubs_hcom_service_context context);

typedef int (*ubs_hcom_service_channel_handler)(ubs_hcom_channel channel, const char *ipPort, uint64_t usrCtx,
                                                const char *payLoad);

typedef int (*ubs_hcom_service_request_handler)(ubs_hcom_service_context ctx, uint64_t usrCtx);

typedef int (*ubs_hcom_psk_use_session_cb)(void *ssl, const void *md, const unsigned char **id, size_t *idlen,
                                           void **sess);

typedef int (*ubs_hcom_psk_find_session_cb)(void *ssl, const unsigned char *identity, size_t identityLen, void **sess);

typedef enum {
    C_SERVICE_BUSY_POLLING = 0,
    C_SERVICE_EVENT_POLLING = 1,
} ubs_hcom_service_worker_mode;

typedef enum {
    C_CLIENT_WORKER_POLL = 0,
    C_CLIENT_SELF_POLL_BUSY = 1,
    C_CLIENT_SELF_POLL_EVENT = 2,
    C_CLIENT_UNKNOWN = 255,
} ubs_hcom_service_polling_mode;

typedef enum {
    C_CHANNEL_FUNC_CB = 0,
    C_CHANNEL_GLOBAL_CB = 1,
} ubs_hcom_channel_cb_type;

typedef enum {
    C_SERVICE_RDMA = 0,
    C_SERVICE_TCP = 1,
    C_SERVICE_UDS = 2,
    C_SERVICE_SHM = 3,
    C_SERVICE_UBC = 7,
    C_SERVICE_UNKNOWN = 255,
} ubs_hcom_service_type;

typedef enum {
    C_CHANNEL_BROKEN_ALL = 0,
    C_CHANNEL_RECONNECT = 1,
    C_CHANNEL_KEEP_ALIVE = 2,
} ubs_hcom_service_channel_policy;

typedef enum {
    C_SERVICE_REQUEST_RECEIVED = 0,
    C_SERVICE_REQUEST_POSTED = 1,
    C_SERVICE_READWRITE_DONE = 2,
} ubs_hcom_service_handler_type;

typedef enum {
    SERVICE_ROUND_ROBIN = 0,
    SERVICE_HASH_IP_PORT = 1,
} ubs_hcom_service_lb_policy;

typedef enum {
    C_SERVICE_TLS_1_2 = 771,
    C_SERVICE_TLS_1_3 = 772,
} ubs_hcom_service_tls_version;

typedef enum {
    C_SERVICE_AES_GCM_128 = 0,
    C_SERVICE_AES_GCM_256 = 1,
    C_SERVICE_AES_CCM_128 = 2,
    C_SERVICE_CHACHA20_POLY1305 = 3,
} ubs_hcom_service_cipher_suite;

typedef struct {
    uint32_t maxSendRecvDataSize;
    uint16_t workerGroupId;
    uint16_t workerGroupThreadCount;
    ubs_hcom_service_worker_mode workerGroupMode;
    int8_t workerThreadPriority;
    char workerGroupCpuRange[64];
    uint8_t disableMemPoolThreadCache;
} ubs_hcom_service_options;

typedef struct {
    ubs_hcom_channel_cb_func cb;
    void *arg;
} ubs_hcom_channel_callback;

typedef struct {
    uint16_t clientGroupId;
    uint16_t serverGroupId;
    uint8_t linkCount;
    ubs_hcom_service_polling_mode mode;
    ubs_hcom_channel_cb_type cbType;
    char payLoad[512];
} ubs_hcom_service_connect_options;

typedef struct {
    void *address;
    uint32_t size;
    uint64_t key;
    uint16_t opcode;
} ubs_hcom_channel_request;

typedef struct {
    void *address;
    uint32_t size;
    int16_t errorCode;
} ubs_hcom_channel_response;

typedef struct {
    void *rspCtx;
    int16_t errorCode;
} ubs_hcom_channel_reply_context;

typedef struct {
    uint64_t keys[4];
    uint64_t tokens[4];
    uint8_t eid[16];
} ubs_hcom_oneside_key;

typedef struct {
    uintptr_t lAddress;
    ubs_hcom_oneside_key lKey;
    uint64_t size;
} ubs_hcom_mr_info;

int ubs_hcom_mem_allocator_create(ubs_hcom_memory_allocator_type t, ubs_hcom_memory_allocator_options *options,
                                  ubs_hcom_memory_allocator *allocator);
int ubs_hcom_mem_allocator_destroy(ubs_hcom_memory_allocator allocator);
int ubs_hcom_mem_allocator_set_mr_key(ubs_hcom_memory_allocator allocator, uint64_t mrKey);
void ubs_hcom_set_log_handler(ubs_hcom_log_handler h);
int ubs_hcom_service_create(ubs_hcom_service_type t, const char *name, ubs_hcom_service_options options,
                            ubs_hcom_service *service);
int ubs_hcom_service_bind(ubs_hcom_service service, const char *listenerUrl, ubs_hcom_service_channel_handler h);
int ubs_hcom_service_start(ubs_hcom_service service);
int ubs_hcom_service_destroy(ubs_hcom_service service, const char *name);
int ubs_hcom_service_connect(ubs_hcom_service service, const char *serverUrl, ubs_hcom_channel *channel,
                             ubs_hcom_service_connect_options options);
int ubs_hcom_service_disconnect(ubs_hcom_service service, ubs_hcom_channel channel);
int ubs_hcom_service_get_memory_region_info(ubs_hcom_memory_region mr, ubs_hcom_mr_info *info);
int ubs_hcom_service_register_assign_memory_region(ubs_hcom_service service, uintptr_t address, uint64_t size,
                                                   ubs_hcom_memory_region *mr);
int ubs_hcom_service_destroy_memory_region(ubs_hcom_service service, ubs_hcom_memory_region mr);
void ubs_hcom_service_register_broken_handler(ubs_hcom_service service, ubs_hcom_service_channel_handler h,
                                              ubs_hcom_service_channel_policy policy, uint64_t usrCtx);
void ubs_hcom_service_register_handler(ubs_hcom_service service, ubs_hcom_service_handler_type t,
                                       ubs_hcom_service_request_handler h, uint64_t usrCtx);
void ubs_hcom_service_set_lbpolicy(ubs_hcom_service service, ubs_hcom_service_lb_policy lbPolicy);
void ubs_hcom_service_set_tls_opt(ubs_hcom_service service, bool enableTls, ubs_hcom_service_tls_version version,
                                  ubs_hcom_service_cipher_suite cipherSuite, ubs_hcom_tls_get_cert_cb certCb,
                                  ubs_hcom_tls_get_pk_cb priKeyCb, ubs_hcom_tls_get_ca_cb caCb,
                                  ubs_hcom_psk_use_session_cb pskUseCb, ubs_hcom_psk_find_session_cb pskFindCb);
void ubs_hcom_service_set_ipmask(ubs_hcom_service service, const char *ipMask);
void ubs_hcom_service_set_sq_size(ubs_hcom_service service, uint32_t sqSize);
void ubs_hcom_service_set_rq_size(ubs_hcom_service service, uint32_t rqSize);
void ubs_hcom_service_set_prepost_size(ubs_hcom_service service, uint32_t prePostSize);
void ubs_hcom_service_set_max_connection_cnt(ubs_hcom_service service, uint32_t maxConnCount);
void ubs_hcom_service_set_heartbeat_opt(ubs_hcom_service service, uint16_t idleSec, uint16_t probeTimes,
                                        uint16_t intervalSec);
void ubs_hcom_service_set_max_send_recv_data_cnt(ubs_hcom_service service, uint32_t maxSendRecvDataCount);
void ubs_hcom_service_set_ctx_store_capacity(ubs_hcom_service service, uint32_t ctxStoreCapacity);
void ubs_hcom_channel_refer(ubs_hcom_channel channel);
void ubs_hcom_channel_derefer(ubs_hcom_channel channel);
int ubs_hcom_channel_call(ubs_hcom_channel channel, ubs_hcom_channel_request req, ubs_hcom_channel_response *rsp,
                          ubs_hcom_channel_callback *cb);
int ubs_hcom_channel_reply(ubs_hcom_channel channel, ubs_hcom_channel_request req, ubs_hcom_channel_reply_context ctx,
                           ubs_hcom_channel_callback *cb);
void ubs_hcom_channel_set_timeout(ubs_hcom_channel channel, int16_t oneSideTimeout, int16_t twoSideTimeout);
uint64_t ubs_hcom_channel_get_id(ubs_hcom_channel channel);
int ubs_hcom_channel_get_remote_uds_id_info(ubs_hcom_channel channel, ubs_hcom_uds_id_info *idInfo);
int ubs_hcom_context_get_rspctx(ubs_hcom_service_context context, ubs_hcom_channel_reply_context *rspCtx);
int ubs_hcom_context_get_channel(ubs_hcom_service_context context, ubs_hcom_channel *channel);
int ubs_hcom_context_get_result(ubs_hcom_service_context context, int *result);
void *ubs_hcom_context_get_data(ubs_hcom_service_context context);
uint32_t ubs_hcom_context_get_datalen(ubs_hcom_service_context context);

#ifdef __cplusplus
}
#endif
#endif
