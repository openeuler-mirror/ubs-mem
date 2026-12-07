/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_SERVICE_H
#define UBSM_TEST_HCOM_SERVICE_H
#include "hcom_service_context.h"

namespace ock::hcom {
enum class UBSHcomServiceProtocol {};
enum class UBSHcomWorkerMode {};
enum UBSHcomServiceLBPolicy { NET_ROUND_ROBIN };
enum class UBSHcomChannelBrokenPolicy { BROKEN_ALL };
struct UBSHcomServiceOptions {
    bool enableMemPoolThreadCache{};
    UBSHcomWorkerMode workerGroupMode{};
    uint16_t workerGroupThreadCount{};
    uint32_t maxSendRecvDataSize{};
};
struct UBSHcomConnectOptions {
    uint32_t linkCount{};
    std::string payload;
};
struct UBSHcomHeartBeatOptions {
    uint32_t heartBeatIdleSec{};
};
struct UBSHcomTlsOptions {
    UBSHcomTLSCaCallback caCb;
    UBSHcomTLSCertificationCallback cfCb;
    UBSHcomTLSPrivateKeyCallback pkCb;
    UBSHcomNetCipherSuite netCipherSuite{};
    bool enableTls{};
};
struct UBSHcomMemoryKey {
    uint32_t keys[1]{};
};
struct UBSHcomRegMemoryRegion {
    void GetMemoryKey(UBSHcomMemoryKey &) const {}
};
using UBSHcomServiceNewChannelHandler =
    std::function<int(const std::string &, const UBSHcomChannelPtr &, const std::string &)>;
using UBSHcomServiceChannelBrokenHandler = std::function<void(const UBSHcomChannelPtr &)>;
using UBSHcomServiceRecvHandler = std::function<int(UBSHcomServiceContext &)>;
using UBSHcomServiceSendHandler = std::function<int(const UBSHcomServiceContext &)>;
using UBSHcomServiceOneSideDoneHandler = std::function<int(const UBSHcomServiceContext &)>;

class UBSHcomService {
public:
    static UBSHcomService *Create(UBSHcomServiceProtocol, const std::string &, const UBSHcomServiceOptions &);
    static int Destroy(const std::string &);
    int Start();
    int Bind(const std::string &, const UBSHcomServiceNewChannelHandler &)
    {
        return -ENOSYS;
    }
    int Connect(const std::string &, UBSHcomChannelPtr &, const UBSHcomConnectOptions &)
    {
        return -ENOSYS;
    }
    void Disconnect(const UBSHcomChannelPtr &) {}
    int RegisterMemoryRegion(uintptr_t, uint64_t, UBSHcomRegMemoryRegion &);
    void DestroyMemoryRegion(UBSHcomRegMemoryRegion &) {}
    void SetConnectLBPolicy(UBSHcomServiceLBPolicy) {}
    void SetSendQueueSize(uint32_t) {}
    void SetRecvQueueSize(uint32_t) {}
    void SetQueuePrePostSize(uint32_t) {}
    void SetCtxStoreCapacity(uint32_t) {}
    void SetMaxConnectionCount(uint32_t) {}
    void SetMaxSendRecvDataCount(uint32_t) {}
    void SetHeartBeatOptions(const UBSHcomHeartBeatOptions &) {}
    void SetDeviceIpMask(const std::vector<std::string> &) {}
    void SetTlsOptions(const UBSHcomTlsOptions &) {}
    void RegisterChannelBrokenHandler(const UBSHcomServiceChannelBrokenHandler &, UBSHcomChannelBrokenPolicy) {}
    void RegisterRecvHandler(const UBSHcomServiceRecvHandler &) {}
    void RegisterSendHandler(const UBSHcomServiceSendHandler &) {}
    void RegisterOneSideHandler(const UBSHcomServiceOneSideDoneHandler &) {}
};
} // namespace ock::hcom
#endif
