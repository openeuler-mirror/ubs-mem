/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_SERVICE_CHANNEL_H
#define UBSM_TEST_HCOM_SERVICE_CHANNEL_H
#include "hcom.h"

namespace ock::hcom {
class UBSHcomServiceContext;
using Callback = std::function<void(UBSHcomServiceContext &)>;
template <typename F, typename Arg>
Callback *UBSHcomNewCallback(F fn, Arg arg)
{
    return new Callback(std::bind(fn, arg));
}
struct UBSHcomRequest {
    void *address{};
    uint32_t size{};
    uint16_t opcode{};
};
struct UBSHcomResponse {
    void *address{};
    uint32_t size{};
};
struct UBSHcomReplyContext {
    UBSHcomReplyContext(uintptr_t, int16_t) {}
};
class UBSHcomChannel {
public:
    uint64_t GetId() const
    {
        return 0;
    }
    int GetRemoteUdsIdInfo(UBSHcomNetUdsIdInfo &) const
    {
        return -ENOSYS;
    }
    std::string GetPeerConnectPayload() const
    {
        return {};
    }
    void SetChannelTimeOut(int16_t, int16_t) {}
    int Call(const UBSHcomRequest &, UBSHcomResponse &)
    {
        return -ENOSYS;
    }
    int Reply(const UBSHcomReplyContext &, const UBSHcomRequest &, const Callback *done)
    {
        delete done;
        return -ENOSYS;
    }
};
class UBSHcomChannelPtr : public std::shared_ptr<UBSHcomChannel> {
public:
    using std::shared_ptr<UBSHcomChannel>::shared_ptr;
    UBSHcomChannel *Get() const
    {
        return get();
    }
};
} // namespace ock::hcom
#endif
