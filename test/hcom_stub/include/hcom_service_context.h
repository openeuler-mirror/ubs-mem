/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_SERVICE_CONTEXT_H
#define UBSM_TEST_HCOM_SERVICE_CONTEXT_H
#include "hcom_service_channel.h"

namespace ock::hcom {
class UBSHcomServiceContext {
public:
    void *MessageData() const
    {
        return nullptr;
    }
    uint32_t MessageDataLen() const
    {
        return 0;
    }
    int Result() const
    {
        return -ENOSYS;
    }
    uintptr_t RspCtx() const
    {
        return 0;
    }
    UBSHcomChannelPtr Channel() const
    {
        return nullptr;
    }
};
} // namespace ock::hcom
#endif
