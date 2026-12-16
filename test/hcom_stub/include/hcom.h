/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_H
#define UBSM_TEST_HCOM_H
#define UBSM_TEST_HCOM_STUB 1

#include <malloc.h>
#include <cerrno>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace ock::hcom {
enum UBSHcomNetCipherSuite { AES_GCM_128, AES_GCM_256, AES_CCM_128, CHACHA20_POLY1305 };
enum class UBSHcomPeerCertVerifyType { VERIFY_BY_DEFAULT = 1 };
using UBSHcomTLSEraseKeypass = std::function<void(void *, int)>;
using UBSHcomTLSCertVerifyCallback = std::function<int(void *, const char *)>;
using UBSHcomTLSCaCallback = std::function<bool(const std::string &, std::string &, std::string &,
                                                UBSHcomPeerCertVerifyType &, UBSHcomTLSCertVerifyCallback &)>;
using UBSHcomTLSCertificationCallback = std::function<bool(const std::string &, std::string &)>;
using UBSHcomTLSPrivateKeyCallback =
    std::function<bool(const std::string &, std::string &, void *&, int &, UBSHcomTLSEraseKeypass &)>;
struct UBSHcomNetUdsIdInfo {
    uint32_t pid{}, uid{}, gid{};
};
class NetLogger {
public:
    static NetLogger *Instance()
    {
        static NetLogger logger;
        return &logger;
    }
    void SetExternalLogFunction(void (*)(int, const char *)) {}
};

constexpr uint32_t NN_NO4096 = 4096;
enum UBSHcomNetMemoryAllocatorType { DYNAMIC_SIZE_WITH_CACHE };
enum UBSHcomCacheTierPolicy { TIER_POWER };
struct UBSHcomNetMemoryAllocatorOptions {
    uintptr_t address{};
    uint64_t size{};
    uint32_t minBlockSize{}, cacheTierCount{}, cacheBlockCountPerTier{}, bucketCount{};
    bool alignedAddress{};
    UBSHcomCacheTierPolicy cacheTierPolicy{};
};
class UBSHcomNetMemoryAllocator;
using UBSHcomNetMemoryAllocatorPtr = std::shared_ptr<UBSHcomNetMemoryAllocator>;
class UBSHcomNetMemoryAllocator {
public:
    static int Create(UBSHcomNetMemoryAllocatorType, const UBSHcomNetMemoryAllocatorOptions &,
                      UBSHcomNetMemoryAllocatorPtr &allocator);
    void MrKey(uint32_t) {}
};
} // namespace ock::hcom
#endif
