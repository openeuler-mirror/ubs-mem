/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025-2025. All rights reserved.
 */
#include <dlfcn.h>
#include <gtest/gtest.h>
#include <sys/mman.h>
#include <cerrno>
#include <limits>
#include <mockcpp/mockcpp.hpp>
#include <stdexcept>
#include "securec.h"

#define private public
#include "UbseMemExecutor.h"
#undef private
#include "ubs_mem.h"
#include "RackMemShm.h"
#include "app_ipc_stub.h"
#include "mx_shm.h"
#include "rack_mem_err.h"
#include "rack_mem_lib.h"
#include "shm_ipc_command.h"
#include "system_adapter.h"

#define MOCKER_CPP(api, TT) (MOCKCPP_NS::mockAPI((#api), (reinterpret_cast<TT>(api))))
namespace UT {
using namespace ock::mxmd;
using namespace ock::common;
using namespace ock::ubsm;
const auto PAGE_SIZE = static_cast<size_t>(sysconf(_SC_PAGESIZE));

class UbsmemShmemAllocateTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        valid_size = 4194304; // 4194304 是需要接近的 pageSize
        valid_flags = UBSM_FLAG_CACHE;
        valid_mode = 0644;
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_region_name = "default";
    std::string valid_name = "valid_name";
    size_t valid_size;
    uint64_t valid_flags;
    mode_t valid_mode;
};

TEST_F(UbsmemShmemAllocateTest, NormalCase)
{
    MOCKER_CPP(&MxmComIpcClientSend, int (*)(uint16_t opCode, MsgBase *request, MsgBase *response))
        .stubs()
        .will(invoke(MxmShmIpcClientSendStub));
    MOCKER_CPP(&RackMemShm::UbsMemShmCreate,
               uint32_t(*)(const std::string &regionName, const std::string &name, uint64_t size,
                           const std::string &baseNid, const SHMRegionDesc &shmRegion, int flags, mode_t mode))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_allocate(valid_region_name.c_str(), valid_name.c_str(), valid_size, valid_mode,
                                             valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, NormalCaseIpcStub)
{
    MOCKER_CPP(&MxmComIpcClientSend, int (*)(uint16_t opCode, MsgBase *request, MsgBase *response))
        .stubs()
        .will(invoke(MxmShmIpcClientSendStub));

    EXPECT_EQ(UBSM_OK, ubsmem_shmem_allocate(valid_region_name.c_str(), valid_name.c_str(), valid_size, valid_mode,
                                             valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, RegionNameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate(nullptr, valid_name.c_str(), valid_size, valid_mode, valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, NameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate(valid_region_name.c_str(), nullptr, valid_size, valid_mode, valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, RegionNameZeroLength)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate("", valid_name.c_str(), valid_size, valid_mode, valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, NameZeroLength)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate(valid_region_name.c_str(), "", valid_size, valid_mode, valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, NameTooLong)
{
    std::string longName = std::string(MAX_SHM_NAME_LENGTH, 'a');
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate(valid_region_name.c_str(), longName.c_str(), valid_size, valid_mode, valid_flags));
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_allocate(longName.c_str(), valid_name.c_str(), valid_size, valid_mode, valid_flags));
}

TEST_F(UbsmemShmemAllocateTest, NameCapacityIncludesTerminator)
{
    MOCKER_CPP(&MxmComIpcClientSend, int (*)(uint16_t, MsgBase *, MsgBase *))
        .stubs()
        .will(invoke(MxmShmIpcClientSendStub));
    MOCKER_CPP(&RackMemShm::UbsMemShmCreate,
               uint32_t(*)(RackMemShm *, const std::string &, const std::string &, uint64_t, const std::string &,
                           const SHMRegionDesc &, uint64_t, mode_t))
        .stubs()
        .will(returnValue(static_cast<uint32_t>(MXM_OK)));
    for (const size_t length : {46UL, 47UL}) {
        const std::string name(length, 'a');
        EXPECT_EQ(ubsmem_shmem_allocate(valid_region_name.c_str(), name.c_str(), valid_size, valid_mode, valid_flags),
                  UBSM_OK);
    }
    const std::string name(48, 'a');
    EXPECT_EQ(ubsmem_shmem_allocate(valid_region_name.c_str(), name.c_str(), valid_size, valid_mode, valid_flags),
              UBSM_ERR_PARAM_INVALID);
    char unterminated[MAX_SHM_NAME_LENGTH];
    memset(unterminated, 'a', sizeof(unterminated));
    EXPECT_EQ(ubsmem_shmem_allocate(valid_region_name.c_str(), unterminated, valid_size, valid_mode, valid_flags),
              UBSM_ERR_PARAM_INVALID);
}

TEST_F(UbsmemShmemAllocateTest, FlagsInvalid)
{
    uint64_t invalid_flags = 0xFFFFFFFF; // 无效的标志
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_allocate(valid_region_name.c_str(), valid_name.c_str(), valid_size,
                                                            valid_mode, invalid_flags));
}

TEST_F(UbsmemShmemAllocateTest, LegacyPoolPreservesHostOrderSocketAndSizes)
{
    const ubs_mem_providers_t providers{1, 2, {"host2", "host1"}, {4UL << 20, 8UL << 20}};
    for (const uint64_t flags : {0UL, UBSM_FLAG_MULTINODE_CUSTOM_SIZE}) {
        const std::vector<uint64_t> sizes = flags ? std::vector<uint64_t>{4UL << 20, 8UL << 20} :
                                                    std::vector<uint64_t>{};
        MOCKER_CPP(&RackMemShm::UbsMemShmCreateMultiNodePool,
                   uint32_t(*)(RackMemShm *, const std::string &, uint64_t, mode_t, uint64_t,
                               const std::vector<uint32_t> &, const std::vector<std::string> &,
                               const std::vector<uint64_t> &, const std::vector<std::string> &))
            .expects(once())
            .with(any(), any(), any(), any(), eq(flags), eq(std::vector<uint32_t>{1, 1}),
                  eq(std::vector<std::string>{"host2", "host1"}), eq(sizes), eq(std::vector<std::string>{}))
            .will(returnValue(static_cast<uint32_t>(UBSM_OK)));
        EXPECT_EQ(UBSM_OK, ubsmem_shmem_allocate_with_multi_provider("pool", flags ? 12UL << 20 : 8UL << 20, valid_mode,
                                                                     flags, &providers));
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
}

TEST_F(UbsmemShmemAllocateTest, LegacyPoolRejectsInvalidProvidersBeforeIpc)
{
    MOCKER(ShmIpcCommand::IpcCallShmCreateMultiNodePool).expects(never());
    auto create = [&](const ubs_mem_providers_t *providers) {
        return ubsmem_shmem_allocate_with_multi_provider("pool", 8UL << 20, valid_mode, 0, providers);
    };
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, create(nullptr));
    ubs_mem_providers_t providers{0, MAX_MULTINODE_HOST_NUM + 1, {"host1", "host2"}, {}};
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, create(&providers));
    providers.host_count = 1;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, create(&providers));
    providers.host_count = 2;
    providers.socket_id = UINT32_MAX;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, create(&providers));
    providers.socket_id = 0;
    std::fill_n(providers.host_names[0], MAX_HOST_NAME_DESC_LENGTH, 'x');
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, create(&providers));
}

static ubs_mem_providers_v2_t BuildMultiNodeProviders()
{
    ubs_mem_providers_v2_t providers{};
    providers.provider_count = 2;
    EXPECT_EQ(strcpy_s(providers.providers[0].host_name, sizeof(providers.providers[0].host_name), "host1"), EOK);
    EXPECT_EQ(strcpy_s(providers.providers[1].host_name, sizeof(providers.providers[1].host_name), "host2"), EOK);
    return providers;
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeRejectsInvalidEqualSharesBeforeIpc)
{
    auto providers = BuildMultiNodeProviders();
    MOCKER(ShmIpcCommand::IpcCallShmCreateMultiNodePool).expects(never());
    // With two members, truncating the odd byte would otherwise produce an aligned share.
    for (const size_t size : {0UL, (8UL << 20) + 1, 12UL << 20}) {
        EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("even_pool", size, valid_mode, 0, &providers),
                  UBSM_ERR_PARAM_INVALID);
    }
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeCreateConvertsExceptionsToPublicErrors)
{
    auto providers = BuildMultiNodeProviders();
    MOCKER(ShmIpcCommand::IpcCallShmCreateMultiNodePool)
        .expects(exactly(2))
        .will(throws(std::bad_alloc()))
        .then(throws(std::runtime_error("IPC failed")));
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("pool", 8UL << 20, valid_mode, 0, &providers),
              UBSM_ERR_MALLOC_FAIL);
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("pool", 8UL << 20, valid_mode, 0, &providers),
              UBSM_ERR_MEMLIB);
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeRejectsInvalidExplicitRegion)
{
    auto providers = BuildMultiNodeProviders();
    ubs_mem_shmem_region_t region{};
    providers.region = &region;
    const auto create = [&]() {
        return ubsmem_shmem_allocate_with_multi_provider_v2("region_pool", 8UL << 20, valid_mode, 0, &providers);
    };
    EXPECT_EQ(create(), UBSM_ERR_PARAM_INVALID);
    region.node_count = MAX_SHMEM_REGION_NODE_NUM + 1;
    EXPECT_EQ(create(), UBSM_ERR_PARAM_INVALID);
    region.node_count = 1;
    EXPECT_EQ(create(), UBSM_ERR_PARAM_INVALID);
    std::fill_n(region.host_names[0], MAX_HOST_NAME_DESC_LENGTH, 'a');
    EXPECT_EQ(create(), UBSM_ERR_PARAM_INVALID);
    const ubs_mem_shmem_region_t duplicate{2, {"host1", "host1"}};
    providers.region = &duplicate;
    EXPECT_EQ(create(), UBSM_ERR_PARAM_INVALID);
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeBaseNameAccepts43BytesAndRejects44)
{
    auto providers = BuildMultiNodeProviders();
    MOCKER_CPP(
        &RackMemShm::UbsMemShmCreateMultiNodePool,
        uint32_t(*)(const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                    const std::vector<std::string> &, const std::vector<uint64_t> &, const std::vector<std::string> &))
        .expects(once())
        .will(returnValue(static_cast<uint32_t>(MXM_OK)));
    const std::string accepted(MAX_SHM_NAME_BYTES - 4, 'a');
    const std::string rejected(MAX_SHM_NAME_BYTES - 3, 'a');
    EXPECT_EQ(
        ubsmem_shmem_allocate_with_multi_provider_v2(accepted.c_str(), 8UL * 1024 * 1024, valid_mode, 0, &providers),
        UBSM_OK);
    EXPECT_EQ(
        ubsmem_shmem_allocate_with_multi_provider_v2(rejected.c_str(), 8UL * 1024 * 1024, valid_mode, 0, &providers),
        UBSM_ERR_PARAM_INVALID);
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeRejectsDuplicateHostSocketBeforeIpc)
{
    auto providers = BuildMultiNodeProviders();
    providers.providers[1] = providers.providers[0];
    MOCKER_CPP(
        &RackMemShm::UbsMemShmCreateMultiNodePool,
        uint32_t(*)(const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                    const std::vector<std::string> &, const std::vector<uint64_t> &, const std::vector<std::string> &))
        .expects(never());
    EXPECT_EQ(
        ubsmem_shmem_allocate_with_multi_provider_v2("duplicate_pool", 8UL * 1024 * 1024, valid_mode, 0, &providers),
        UBSM_ERR_PARAM_INVALID);
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeAcceptsProviderCountsThrough256)
{
    for (const uint32_t count : {17u, 256u, 257u}) {
        ubs_mem_providers_v2_t providers{};
        providers.provider_count = count;
        for (uint32_t index = 0; index < std::min(count, uint32_t{MAX_MULTINODE_PROVIDER_NUM}); ++index) {
            const auto host = "host" + std::to_string(index);
            ASSERT_EQ(strcpy_s(providers.providers[index].host_name, sizeof(providers.providers[index].host_name),
                               host.c_str()),
                      EOK);
        }
        MOCKER_CPP(&RackMemShm::UbsMemShmCreateMultiNodePool,
                   uint32_t(*)(const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                               const std::vector<std::string> &, const std::vector<uint64_t> &,
                               const std::vector<std::string> &))
            .expects(count > MAX_MULTINODE_PROVIDER_NUM ? never() : once())
            .will(returnValue(static_cast<uint32_t>(MXM_OK)));
        EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("large_pool", count * 4UL * 1024 * 1024, valid_mode, 0,
                                                               &providers),
                  count > MAX_MULTINODE_PROVIDER_NUM ? UBSM_ERR_PARAM_INVALID : UBSM_OK);
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeRejectsLockModeBeforeIpc)
{
    auto providers = BuildMultiNodeProviders();
    MOCKER_CPP(
        &RackMemShm::UbsMemShmCreateMultiNodePool,
        uint32_t(*)(const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                    const std::vector<std::string> &, const std::vector<uint64_t> &, const std::vector<std::string> &))
        .expects(never());
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("lock_pool", 8UL * 1024 * 1024, valid_mode,
                                                           UBSM_FLAG_WITH_LOCK, &providers),
              UBSM_ERR_PARAM_INVALID);
    GlobalMockObject::verify();
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeRejectsUnspecifiedPlaneBeforeIpc)
{
    auto providers = BuildMultiNodeProviders();
    providers.providers[1].socket_id = UINT32_MAX;
    MOCKER_CPP(
        &RackMemShm::UbsMemShmCreateMultiNodePool,
        uint32_t(*)(RackMemShm *, const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                    const std::vector<std::string> &, const std::vector<uint64_t> &, const std::vector<std::string> &))
        .expects(never());
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("plane_pool", 8UL * 1024 * 1024, valid_mode, 0, &providers),
              UBSM_ERR_PARAM_INVALID);
    GlobalMockObject::verify();
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeForwardsDifferentSocketsOnOneHost)
{
    auto providers = BuildMultiNodeProviders();
    providers.providers[1] = providers.providers[0];
    const ubs_mem_shmem_region_t region{1, {"host1"}};
    providers.region = &region;
    for (const uint32_t socketId : {1u, 2u}) {
        providers.providers[1].socket_id = socketId;
        MOCKER_CPP(&RackMemShm::UbsMemShmCreateMultiNodePool,
                   uint32_t(*)(RackMemShm *, const std::string &, uint64_t, mode_t, uint64_t,
                               const std::vector<uint32_t> &, const std::vector<std::string> &,
                               const std::vector<uint64_t> &, const std::vector<std::string> &))
            .expects(once())
            .with(any(), any(), any(), any(), any(), eq(std::vector<uint32_t>{0, socketId}), any(), any(),
                  eq(std::vector<std::string>{"host1"}))
            .will(returnValue(static_cast<uint32_t>(UBSM_OK)));
        EXPECT_EQ(
            ubsmem_shmem_allocate_with_multi_provider_v2("plane_pool", 8UL * 1024 * 1024, valid_mode, 0, &providers),
            UBSM_OK);
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeCustomHostSizesSuccess)
{
    auto providers = BuildMultiNodeProviders();
    providers.providers[0].size = 4UL * 1024 * 1024;
    providers.providers[1].size = 8UL * 1024 * 1024;
    MOCKER_CPP(
        &RackMemShm::UbsMemShmCreateMultiNodePool,
        uint32_t(*)(const std::string &, uint64_t, mode_t, uint64_t, const std::vector<uint32_t> &,
                    const std::vector<std::string> &, const std::vector<uint64_t> &, const std::vector<std::string> &))
        .stubs()
        .will(returnValue(static_cast<uint32_t>(UBSM_OK)));

    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("pool", 12UL * 1024 * 1024, valid_mode,
                                                           UBSM_FLAG_MULTINODE_CUSTOM_SIZE, &providers),
              UBSM_OK);
}

TEST_F(UbsmemShmemAllocateTest, MultiNodeCustomHostSizesInvalid)
{
    auto providers = BuildMultiNodeProviders();
    providers.providers[0].size = 4UL * 1024 * 1024;
    providers.providers[1].size = 4UL * 1024 * 1024;
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("pool", 12UL * 1024 * 1024, valid_mode,
                                                           UBSM_FLAG_MULTINODE_CUSTOM_SIZE, &providers),
              UBSM_ERR_PARAM_INVALID);

    providers.providers[1].size = 6UL * 1024 * 1024;
    EXPECT_EQ(ubsmem_shmem_allocate_with_multi_provider_v2("pool", 10UL * 1024 * 1024, valid_mode,
                                                           UBSM_FLAG_MULTINODE_CUSTOM_SIZE, &providers),
              UBSM_ERR_PARAM_INVALID);
}

class UbsmemShmemDeallocateTest : public ::testing::Test {
protected:
    void SetUp() override {}

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string validName = "valid_name";
};

TEST_F(UbsmemShmemDeallocateTest, NormalCase)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmDelete,
               uint32_t(*)(const std::string &regionName, const std::string &name, uint64_t size,
                           const std::string &baseNid, const SHMRegionDesc &shmRegion, int flags, mode_t mode))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_deallocate(validName.c_str()));
}

TEST_F(UbsmemShmemDeallocateTest, NameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate(nullptr));
}

TEST_F(UbsmemShmemDeallocateTest, NameZeroLength)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate(""));
}

TEST_F(UbsmemShmemDeallocateTest, NameTooLong)
{
    std::string longName = std::string(MAX_SHM_NAME_LENGTH, 'a');
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate(longName.c_str()));
}

TEST_F(UbsmemShmemDeallocateTest, DeleteFailed)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmDelete,
               uint32_t(*)(const std::string &regionName, const std::string &name, uint64_t size,
                           const std::string &baseNid, const SHMRegionDesc &shmRegion, int flags, mode_t mode))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_MALLOC_FAIL)));
    EXPECT_EQ(UBSM_ERR_MALLOC_FAIL, ubsmem_shmem_deallocate(validName.c_str())); // 6022 是预期的返回值
}

TEST_F(UbsmemShmemDeallocateTest, MultiNodeNormalCase)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmDeleteMultiNodePool, uint32_t(*)(const std::string &name))
        .stubs()
        .will(returnValue(static_cast<uint32_t>(UBSM_OK)));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_deallocate_with_multi_provider(validName.c_str()));
}

TEST_F(UbsmemShmemDeallocateTest, MultiNodeNameInvalid)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate_with_multi_provider(nullptr));
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate_with_multi_provider(""));
    const std::string longName(MAX_SHM_NAME_LENGTH + 1, 'a');
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_deallocate_with_multi_provider(longName.c_str()));
}

TEST_F(UbsmemShmemDeallocateTest, MultiNodeDeleteFailed)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmDeleteMultiNodePool, uint32_t(*)(const std::string &name))
        .stubs()
        .will(returnValue(static_cast<uint32_t>(MXM_ERR_MALLOC_FAIL)));
    EXPECT_EQ(UBSM_ERR_MALLOC_FAIL, ubsmem_shmem_deallocate_with_multi_provider(validName.c_str()));
}

class UbsmemShmemReserveGvaTest : public ::testing::Test {
protected:
    void TearDown() override
    {
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

TEST_F(UbsmemShmemReserveGvaTest, ReservesAtFixedBaseWithoutReplacingMappings)
{
    auto *base = reinterpret_cast<void *>(0x200000000000ULL);
    MOCKER(SystemAdapter::MemoryMap)
        .expects(once())
        .with(eq(base), eq(PAGE_SIZE), eq(PROT_NONE), eq(MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE), eq(-1),
              eq(static_cast<off_t>(0)))
        .will(returnValue(base));
    void *address = nullptr;
    EXPECT_EQ(ubsmem_shmem_reserve_gva(nullptr, PAGE_SIZE, &address), UBSM_OK);
    EXPECT_EQ(address, base);
}

TEST_F(UbsmemShmemReserveGvaTest, ReservesAtCallerAddress)
{
    auto *base = reinterpret_cast<void *>(0x210000000000ULL);
    MOCKER(SystemAdapter::MemoryMap)
        .expects(once())
        .with(eq(base), eq(PAGE_SIZE), eq(PROT_NONE), eq(MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE), eq(-1),
              eq(static_cast<off_t>(0)))
        .will(returnValue(base));
    void *address = nullptr;
    EXPECT_EQ(ubsmem_shmem_reserve_gva(base, PAGE_SIZE, &address), UBSM_OK);
    EXPECT_EQ(address, base);
}

TEST_F(UbsmemShmemReserveGvaTest, AcceptsMaximumReservationLength)
{
    constexpr size_t maxLength = 128ULL << 40;
    auto *base = reinterpret_cast<void *>(0x200000000000ULL);
    MOCKER(SystemAdapter::MemoryMap)
        .expects(once())
        .with(eq(base), eq(maxLength), eq(PROT_NONE), eq(MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE), eq(-1),
              eq(static_cast<off_t>(0)))
        .will(returnValue(base));
    void *address = nullptr;
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_reserve_gva(nullptr, maxLength, &address));
    EXPECT_EQ(base, address);
}

TEST_F(UbsmemShmemReserveGvaTest, RejectsOversizedReservationBeforeMmap)
{
    MOCKER(SystemAdapter::MemoryMap).expects(never());
    void *address = nullptr;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_reserve_gva(nullptr, (128ULL << 40) + PAGE_SIZE, &address));
    EXPECT_EQ(nullptr, address);
}

TEST_F(UbsmemShmemReserveGvaTest, RejectsUnalignedOrOverflowingAddress)
{
    MOCKER(SystemAdapter::MemoryMap).expects(never());
    auto *unaligned = reinterpret_cast<void *>(0x210000000001ULL);
    auto *lastPage = reinterpret_cast<void *>(std::numeric_limits<uintptr_t>::max() - (PAGE_SIZE - 1));
    void *address = nullptr;
    if (PAGE_SIZE > FOUR_KB) {
        auto *only4KAligned = reinterpret_cast<void *>(0x210000000000ULL + FOUR_KB);
        EXPECT_EQ(ubsmem_shmem_reserve_gva(only4KAligned, PAGE_SIZE, &address), UBSM_ERR_PARAM_INVALID);
    }
    EXPECT_EQ(ubsmem_shmem_reserve_gva(unaligned, PAGE_SIZE, &address), UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(ubsmem_shmem_reserve_gva(lastPage, PAGE_SIZE, &address), UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(address, nullptr);
}

static void *RejectOccupiedGva(void *, size_t, int, int, int, off_t)
{
    errno = EEXIST;
    return MAP_FAILED;
}

TEST_F(UbsmemShmemReserveGvaTest, ReportsAnOccupiedRange)
{
    MOCKER(SystemAdapter::MemoryMap).expects(once()).will(invoke(RejectOccupiedGva));
    MOCKER(SystemAdapter::MemoryUnMap).expects(never());
    void *address = nullptr;
    EXPECT_EQ(ubsmem_shmem_reserve_gva(nullptr, PAGE_SIZE, &address), UBSM_ERR_ALREADY_EXIST);
    EXPECT_EQ(address, nullptr);
}

TEST_F(UbsmemShmemReserveGvaTest, RejectsUnexpectedAddressAndReleasesIt)
{
    auto *unexpected = reinterpret_cast<void *>(PAGE_SIZE);
    MOCKER(SystemAdapter::MemoryMap).expects(once()).will(returnValue(unexpected));
    MOCKER(SystemAdapter::MemoryUnMap).expects(once()).with(eq(unexpected), eq(PAGE_SIZE)).will(returnValue(0));
    void *address = nullptr;
    EXPECT_EQ(ubsmem_shmem_reserve_gva(nullptr, PAGE_SIZE, &address), UBSM_ERR_NOT_SUPPORTED);
    EXPECT_EQ(address, nullptr);
}

class UbsmemShmemMapTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        valid_name = "valid_name";
        fail_name = "fail_name";
        nullptr_name = "nullptr_name";
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_name;
    std::string fail_name;
    std::string nullptr_name;
};

TEST_F(UbsmemShmemMapTest, NormalCaseLocalPtrIsNil)
{
    void *result_ptr;
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;

    MOCKER_CPP(&RackMemShm::UbsMemShmMmap, int (*)(void *start, size_t mapSize, int prot, int flags,
                                                   const std::string &name, off_t off, void **local_ptr))
        .stubs()
        .will(returnValue(0));

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags,
                                                       valid_name.c_str(), valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, NameNullptr)
{
    void *result_ptr;
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags, nullptr, valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, LocalPtrNullptr)
{
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags,
                                                       valid_name.c_str(), valid_offset, nullptr));
}

TEST_F(UbsmemShmemMapTest, LengthInvalid)
{
    void *result_ptr;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_map(nullptr, 0, valid_prot, valid_flags, valid_name.c_str(), valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, NameZeroLength)
{
    void *result_ptr;
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;
    std::string empty_name = "";

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags,
                                                       empty_name.c_str(), valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, NameTooLong)
{
    void *result_ptr;
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;
    std::string too_long_name = std::string(MAX_SHM_NAME_LENGTH, 'a');

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags,
                                                       too_long_name.c_str(), valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, MapFailed)
{
    void *result_ptr;
    size_t valid_length = 1024;
    off_t valid_offset = 0;
    int valid_prot = PROT_READ | PROT_WRITE;
    int valid_flags = MAP_SHARED;
    MOCKER_CPP(&RackMemShm::UbsMemShmMmap, int (*)(void *start, size_t mapSize, int prot, int flags,
                                                   const std::string &name, off_t off, void **local_ptr))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_shmem_map(nullptr, valid_length, valid_prot, valid_flags, fail_name.c_str(),
                                                   valid_offset, &result_ptr));
}

TEST_F(UbsmemShmemMapTest, MultiProviderMapValidatesParameters)
{
    void *address = nullptr;
    const size_t size = 8UL * 1024 * 1024;
    EXPECT_EQ(ubsmem_shmem_map_with_multi_provider(nullptr, size, PROT_READ, MAP_SHARED, nullptr, 0, &address),
              UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(ubsmem_shmem_map_with_multi_provider(nullptr, size, PROT_READ, MAP_SHARED, "pool", 0, nullptr),
              UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(ubsmem_shmem_map_with_multi_provider(nullptr, size, PROT_READ, MAP_SHARED, "pool", 4096, &address),
              UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(ubsmem_shmem_map_with_multi_provider(nullptr, size, PROT_READ, MAP_PRIVATE, "pool", 0, &address),
              UBSM_ERR_PARAM_INVALID);
}

TEST_F(UbsmemShmemMapTest, MultiProviderMapPropagatesFailure)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmMapMultiNodePool,
               int (*)(void *, size_t, int, int, const std::string &, off_t, void **, size_t))
        .expects(once())
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_EXIST)));
    void *address = nullptr;
    EXPECT_EQ(
        ubsmem_shmem_map_with_multi_provider(nullptr, 8UL * 1024 * 1024, PROT_READ, MAP_SHARED, "pool", 0, &address),
        UBSM_ERR_NOT_FOUND);
    EXPECT_EQ(address, nullptr);
}

TEST_F(UbsmemShmemMapTest, BothMultiProviderLayoutsExposePoolErrors)
{
    constexpr size_t size = 8UL * 1024 * 1024;
    const int internalErrors[] = {MXM_ERR_SHM_POOL_INCOMPLETE, MXM_ERR_SHM_POOL_LAYOUT_CONFLICT};
    const int publicErrors[] = {UBSM_ERR_SHM_POOL_INCOMPLETE, UBSM_ERR_SHM_POOL_LAYOUT_CONFLICT};
    for (size_t index = 0; index < 2; ++index) {
        for (const bool interleaved : {false, true}) {
            MOCKER_CPP(&RackMemShm::UbsMemShmMapMultiNodePool,
                       int (*)(RackMemShm *, void *, size_t, int, int, const std::string &, off_t, void **, size_t))
                .expects(once())
                .will(returnValue(internalErrors[index]));
            void *address = nullptr;
            const auto ret =
                interleaved ?
                    ubsmem_shmem_map_interleaved(nullptr, size, PROT_READ, MAP_SHARED, "pool", size / 2, &address) :
                    ubsmem_shmem_map_with_multi_provider(nullptr, size, PROT_READ, MAP_SHARED, "pool", 0, &address);
            EXPECT_EQ(ret, publicErrors[index]);
            EXPECT_EQ(address, nullptr);
            GlobalMockObject::verify();
            GlobalMockObject::reset();
        }
    }
}

static int CaptureInterleavedMap(RackMemShm *, void *, size_t size, int, int, const std::string &name, off_t offset,
                                 void **result, size_t interleaveSize)
{
    EXPECT_EQ(size, 8UL * 1024 * 1024);
    EXPECT_EQ(name, "pool");
    EXPECT_EQ(offset, 0);
    EXPECT_EQ(interleaveSize, 4UL * 1024 * 1024);
    *result = reinterpret_cast<void *>(0x10000000);
    return MXM_OK;
}

TEST_F(UbsmemShmemMapTest, InterleavedMapForwardsChunkSize)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmMapMultiNodePool,
               int (*)(RackMemShm *, void *, size_t, int, int, const std::string &, off_t, void **, size_t))
        .expects(once())
        .will(invoke(CaptureInterleavedMap));
    void *address = nullptr;
    EXPECT_EQ(ubsmem_shmem_map_interleaved(nullptr, 8UL * 1024 * 1024, PROT_READ, MAP_SHARED, "pool", 4UL * 1024 * 1024,
                                           &address),
              UBSM_OK);
    EXPECT_EQ(address, reinterpret_cast<void *>(0x10000000));
    GlobalMockObject::verify();
}

TEST_F(UbsmemShmemMapTest, InterleavedMapRejectsInvalidChunkSizes)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmMapMultiNodePool,
               int (*)(void *, size_t, int, int, const std::string &, off_t, void **, size_t))
        .expects(never());
    void *address = nullptr;
    for (const size_t chunk : {0UL, 1UL, 3UL * 1024 * 1024}) {
        EXPECT_EQ(
            ubsmem_shmem_map_interleaved(nullptr, 8UL * 1024 * 1024, PROT_READ, MAP_SHARED, "pool", chunk, &address),
            UBSM_ERR_PARAM_INVALID);
    }
    EXPECT_EQ(ubsmem_shmem_map_interleaved(nullptr, 8UL * 1024 * 1024, PROT_READ, MAP_SHARED, nullptr,
                                           4UL * 1024 * 1024, &address),
              UBSM_ERR_PARAM_INVALID);
    EXPECT_EQ(address, nullptr);
    GlobalMockObject::verify();
}

class UbsmemShmemUnmapTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 分配一个有效的内存指针用于测试
        valid_ptr = malloc(PAGE_SIZE);
        fail_ptr = reinterpret_cast<void *>(0xDEADBEEF); // 特殊指针，模拟失败
    }

    void TearDown() override
    {
        if (valid_ptr != nullptr) {
            free(valid_ptr);
            valid_ptr = nullptr;
        }
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    void *valid_ptr;
    void *fail_ptr;
};

TEST_F(UbsmemShmemUnmapTest, NormalCase)
{
    size_t valid_length = 1024;
    MOCKER_CPP(&RackMemShm::UbsMemShmUnmmap, uint32_t(*)(void *start, size_t size)).stubs().will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_unmap(valid_ptr, valid_length));
}

TEST_F(UbsmemShmemUnmapTest, LocalPtrNullptr)
{
    size_t valid_length = 1024;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unmap(nullptr, valid_length));
}

TEST_F(UbsmemShmemUnmapTest, LengthZero)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unmap(valid_ptr, 0));
}

TEST_F(UbsmemShmemUnmapTest, UnmapFailed)
{
    size_t valid_length = 1024;
    MOCKER_CPP(&RackMemShm::UbsMemShmUnmmap, uint32_t(*)(void *start, size_t size))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_PARAM_INVALID)));
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unmap(fail_ptr, valid_length));
}

TEST_F(UbsmemShmemUnmapTest, LengthNeedsRounding)
{
    size_t need_round_length = 100;
    MOCKER_CPP(&RackMemShm::UbsMemShmUnmmap, uint32_t(*)(void *start, size_t size)).stubs().will(returnValue(0));

    EXPECT_EQ(UBSM_OK, ubsmem_shmem_unmap(valid_ptr, need_round_length));
}

class UbsmemShmemSetOwnershipTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 分配一个有效的内存指针用于测试
        valid_ptr = malloc(PAGE_SIZE);

        // 使用 std::string 初始化有效的测试数据
        valid_name = "valid_name";
        fail_name = "fail_name";
    }

    void TearDown() override
    {
        if (valid_ptr != nullptr) {
            free(valid_ptr);
            valid_ptr = nullptr;
        }
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    void *valid_ptr;
    std::string valid_name;
    std::string fail_name;
};

TEST_F(UbsmemShmemSetOwnershipTest, NormalCaseProtNone)
{
    size_t valid_length = PAGE_SIZE;
    MOCKER_CPP(&RackMemShm::UbsMemShmSetOwnerShip,
               int32_t(*)(const std::string &name, void *start, size_t length, ShmOwnStatus status))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_set_ownership(valid_name.c_str(), valid_ptr, valid_length, PROT_NONE));
}

TEST_F(UbsmemShmemSetOwnershipTest, ExposesPoolLayoutConflict)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmSetOwnerShip,
               int32_t(*)(RackMemShm *, const std::string &, void *, size_t, ShmOwnStatus))
        .expects(once())
        .will(returnValue(static_cast<int32_t>(MXM_ERR_SHM_POOL_LAYOUT_CONFLICT)));
    EXPECT_EQ(ubsmem_shmem_set_ownership(valid_name.c_str(), valid_ptr, PAGE_SIZE, PROT_READ),
              UBSM_ERR_SHM_POOL_LAYOUT_CONFLICT);
}

TEST_F(UbsmemShmemSetOwnershipTest, NameNullptr)
{
    size_t valid_length = PAGE_SIZE;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_set_ownership(nullptr, valid_ptr, valid_length, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, NameZeroLength)
{
    size_t valid_length = PAGE_SIZE;
    std::string empty_name = "";
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_set_ownership(empty_name.c_str(), valid_ptr, valid_length, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, NameTooLong)
{
    size_t valid_length = PAGE_SIZE;
    std::string too_long_name = std::string(MAX_SHM_NAME_LENGTH, 'a');
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_set_ownership(too_long_name.c_str(), valid_ptr, valid_length, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, StartNullptr)
{
    size_t valid_length = PAGE_SIZE;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_set_ownership(valid_name.c_str(), nullptr, valid_length, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, LengthZero)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_set_ownership(valid_name.c_str(), valid_ptr, 0, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, LengthNotMultipleOfPageSize)
{
    size_t invalid_length = PAGE_SIZE + 1;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_set_ownership(valid_name.c_str(), valid_ptr, invalid_length, PROT_READ));
}

TEST_F(UbsmemShmemSetOwnershipTest, ProtInvalid)
{
    size_t valid_length = PAGE_SIZE;
    int invalid_prot = PROT_WRITE; // 单独的PROT_WRITE是无效的
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID,
              ubsmem_shmem_set_ownership(valid_name.c_str(), valid_ptr, valid_length, invalid_prot));
}

TEST_F(UbsmemShmemSetOwnershipTest, SetOwnershipFailed)
{
    size_t valid_length = PAGE_SIZE;
    MOCKER_CPP(&RackMemShm::UbsMemShmSetOwnerShip,
               int32_t(*)(const std::string &name, void *start, size_t length, ShmOwnStatus status))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_shmem_set_ownership(fail_name.c_str(), valid_ptr, valid_length, PROT_READ));
}

class UbsmLookupRegionsTest : public ::testing::Test {
protected:
    void SetUp() override {}

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }
};

TEST_F(UbsmLookupRegionsTest, NormalCase)
{
    ubsmem_regions_t regions;
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemLookupResourceRegions,
               uint32_t(*)(const std::string &baseNid, ShmRegionType type, SHMRegions &list))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_lookup_regions(&regions));
}

TEST_F(UbsmLookupRegionsTest, RegionsNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_lookup_regions(nullptr));
}

TEST_F(UbsmLookupRegionsTest, StartRackMemFailed)
{
    ubsmem_regions_t regions;
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(-1));
    EXPECT_EQ(UBSM_ERR_MEMLIB, ubsmem_lookup_regions(&regions));
}

TEST_F(UbsmLookupRegionsTest, LookupResourceRegionsFailed)
{
    ubsmem_regions_t regions;
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemLookupResourceRegions,
               uint32_t(*)(const std::string &baseNid, ShmRegionType type, SHMRegions &list))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_MEMLIB)));
    EXPECT_EQ(UBSM_ERR_MEMLIB, ubsmem_lookup_regions(&regions));
}

class UbsmemCreateRegionTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        valid_region_name = "test_region";
        valid_size = 0;

        empty_region_name = "";
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    const char *valid_region_name{};
    size_t valid_size{};
    ubsmem_region_attributes_t valid_reg_attr{.host_num = 2, .hosts = {{"host1"}, {"host2"}}};

    const char *empty_region_name{};
};

TEST_F(UbsmemCreateRegionTest, RegionNameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_create_region(nullptr, valid_size, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, RegionNameDefault)
{
    EXPECT_EQ(UBSM_ERR_NO_NEEDED, ubsmem_create_region("default", valid_size, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, SizeInvalid)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_create_region("name", 1, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, RegionNameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_create_region(empty_region_name, valid_size, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, RegAttrNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_create_region(valid_region_name, valid_size, nullptr));
}

TEST_F(UbsmemCreateRegionTest, RegAttrInvalid)
{
    ubsmem_region_attributes_t invalid_reg_attr{.host_num = 2, .hosts = {{""}, {"host2"}}};
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_create_region("name", valid_size, &invalid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, LibNotInit)
{
    EXPECT_EQ(UBSM_ERR_MEMLIB, ubsmem_create_region("name", valid_size, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, CreateRegionNetError)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));

    EXPECT_EQ(UBSM_ERR_NET, ubsmem_create_region("name", valid_size, &valid_reg_attr));
}

TEST_F(UbsmemCreateRegionTest, CreateRegion2)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));

    MOCKER_CPP(&MxmComIpcClientSend, int (*)(uint16_t opCode, MsgBase *request, MsgBase *response))
        .stubs()
        .will(invoke(MxmShmIpcClientSendStub));
    EXPECT_EQ(UBSM_CHECK_RESOURCE_ERROR, ubsmem_create_region("name", valid_size, &valid_reg_attr));
}

class UbsmemLookupRegionTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        valid_region_name = "test_region";
        memset_s(&valid_region_desc, 0, sizeof(valid_region_desc), 0);

        // 设置无效的测试数据
        empty_region_name = "";
        long_region_name = std::string(MAX_REGION_NAME_DESC_LENGTH, 'a'); // 超过限制的名称
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_region_name;
    ubsmem_region_desc_t valid_region_desc{};

    std::string empty_region_name;
    std::string long_region_name;
};

TEST_F(UbsmemLookupRegionTest, NormalCase)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemLookupResourceRegion,
               uint32_t(*)(const std::string &regionName, SHMRegionDesc &region))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_lookup_region(valid_region_name.c_str(), &valid_region_desc));
}

TEST_F(UbsmemLookupRegionTest, RegionNameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_lookup_region(nullptr, &valid_region_desc));
}

TEST_F(UbsmemLookupRegionTest, RegionDescNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_lookup_region(valid_region_name.c_str(), nullptr));
}

TEST_F(UbsmemLookupRegionTest, RegionNameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_lookup_region(empty_region_name.c_str(), &valid_region_desc));
}

TEST_F(UbsmemLookupRegionTest, RegionNameTooLong)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_lookup_region(long_region_name.c_str(), &valid_region_desc));
}

TEST_F(UbsmemLookupRegionTest, StartRackMemFailed)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(-1));
    EXPECT_EQ(UBSM_ERR_MEMLIB, ubsmem_lookup_region(valid_region_name.c_str(), &valid_region_desc));
}

TEST_F(UbsmemLookupRegionTest, LookupResourceRegionFailed)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemLookupResourceRegion,
               uint32_t(*)(const std::string &regionName, SHMRegionDesc &region))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_lookup_region(valid_region_name.c_str(), &valid_region_desc));
}

class UbsmemDestroyRegionTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 设置有效的测试数据
        valid_region_name = "test_region";

        // 设置无效的测试数据
        empty_region_name = "";
        long_region_name = std::string(MAX_REGION_NAME_DESC_LENGTH, 'a'); // 超过限制的名称
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_region_name;
    std::string empty_region_name;
    std::string long_region_name;
};

TEST_F(UbsmemDestroyRegionTest, NormalCase)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemDestroyResourceRegion, uint32_t(*)(const std::string &regionName))
        .stubs()
        .will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_destroy_region(valid_region_name.c_str()));
}

TEST_F(UbsmemDestroyRegionTest, RegionNameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_destroy_region(nullptr));
}

TEST_F(UbsmemDestroyRegionTest, RegionNameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_destroy_region(empty_region_name.c_str()));
}

TEST_F(UbsmemDestroyRegionTest, RegionNameTooLong)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_destroy_region(long_region_name.c_str()));
}

TEST_F(UbsmemDestroyRegionTest, StartRackMemFailed)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(static_cast<int>(MXM_ERR_MEMLIB)));
    EXPECT_EQ(UBSM_ERR_MEMLIB, ubsmem_destroy_region(valid_region_name.c_str()));
}

TEST_F(UbsmemDestroyRegionTest, DestroyResourceRegionFailed)
{
    MOCKER_CPP(&RackMemLib::StartRackMem, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&RackMemShm::RackMemDestroyResourceRegion, uint32_t(*)(const std::string &regionName))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_destroy_region(valid_region_name.c_str()));
}

class UbsmemShmemWriteLockTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 设置有效的测试数据
        valid_name = "test_shmem";

        // 设置无效的测试数据
        empty_name = "";
        long_name = std::string(MAX_SHM_NAME_LENGTH, 'a'); // 超过限制的名称
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_name;
    std::string empty_name;
    std::string long_name;
};

TEST_F(UbsmemShmemWriteLockTest, NormalCase)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmWriteLock, uint32_t(*)(const std::string &name)).stubs().will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_write_lock(valid_name.c_str()));
}

TEST_F(UbsmemShmemWriteLockTest, NameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_write_lock(nullptr));
}

TEST_F(UbsmemShmemWriteLockTest, NameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_write_lock(empty_name.c_str()));
}

TEST_F(UbsmemShmemWriteLockTest, NameTooLong)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_write_lock(long_name.c_str()));
}

TEST_F(UbsmemShmemWriteLockTest, WriteLockFailed)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmWriteLock, uint32_t(*)(const std::string &name))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_shmem_write_lock(valid_name.c_str()));
}

class UbsmemShmemReadLockTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 设置有效的测试数据
        valid_name = "test_shmem";

        // 设置无效的测试数据
        empty_name = "";
        long_name = std::string(MAX_SHM_NAME_LENGTH, 'a'); // 超过限制的名称
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_name;
    std::string empty_name;
    std::string long_name;
};

TEST_F(UbsmemShmemReadLockTest, NormalCase)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmReadLock, uint32_t(*)(const std::string &name)).stubs().will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_read_lock(valid_name.c_str()));
}

TEST_F(UbsmemShmemReadLockTest, NameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_read_lock(nullptr));
}

TEST_F(UbsmemShmemReadLockTest, NameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_read_lock(empty_name.c_str()));
}

TEST_F(UbsmemShmemReadLockTest, NameTooLong)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_read_lock(long_name.c_str()));
}

TEST_F(UbsmemShmemReadLockTest, ReadLockFailed)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmReadLock, uint32_t(*)(const std::string &name))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_shmem_read_lock(valid_name.c_str()));
}

class UbsmemShmemUnLockTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        // 设置有效的测试数据
        valid_name = "test_shmem";

        // 设置无效的测试数据
        empty_name = "";
        long_name = std::string(MAX_SHM_NAME_LENGTH, 'a'); // 超过限制的名称
    }

    void TearDown() override
    {
        mockcpp::GlobalMockObject::verify();
        mockcpp::GlobalMockObject::reset();
    }

    std::string valid_name;
    std::string empty_name;
    std::string long_name;
};

TEST_F(UbsmemShmemUnLockTest, NormalCase)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmUnLock, uint32_t(*)(const std::string &name)).stubs().will(returnValue(0));
    EXPECT_EQ(UBSM_OK, ubsmem_shmem_unlock(valid_name.c_str()));
}

TEST_F(UbsmemShmemUnLockTest, NameNullptr)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unlock(nullptr));
}

TEST_F(UbsmemShmemUnLockTest, NameEmpty)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unlock(empty_name.c_str()));
}

TEST_F(UbsmemShmemUnLockTest, NameTooLong)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_unlock(long_name.c_str()));
}

TEST_F(UbsmemShmemUnLockTest, UnLockFailed)
{
    MOCKER_CPP(&RackMemShm::UbsMemShmUnLock, uint32_t(*)(const std::string &name))
        .stubs()
        .will(returnValue(static_cast<int>(MXM_ERR_SHM_NOT_FOUND)));
    EXPECT_EQ(UBSM_ERR_NOT_FOUND, ubsmem_shmem_unlock(valid_name.c_str()));
}

class UbsmemSecuritiesTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }

    void TearDown() override
    {
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

int32_t UbseFaultEventRegisterStub(ubs_mem_shm_fault_handler registerFunc)
{
    return 0;
}
int32_t shmemFaultsFuncStub(const char *shm_name, ubsmem_fault_type_t fault_type)
{
    return 0;
}
void engine_log_callback_register(ubs_engine_log_handler handler) {}

void *RegisterFaultMock(void *handle, const char *name)
{
    std::string nameStr;
    if (name != nullptr) {
        nameStr = name;
    }
    if (nameStr == "ubs_mem_shm_fault_register") {
        return (void *)UbseFaultEventRegisterStub;
    } else if (nameStr == "ubs_engine_log_callback_register") {
        return (void *)engine_log_callback_register;
    }
    return nullptr;
}

TEST_F(UbsmemSecuritiesTest, TestUbsmemLocalNidQueryNull)
{
    uint32_t *nid = nullptr;
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_local_nid_query(nid));
}

TEST_F(UbsmemSecuritiesTest, ShmemLookupRejectsNullOutput)
{
    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_lookup("name", nullptr));
}

TEST_F(UbsmemSecuritiesTest, TestUbsmemLocalNidQueryNull01)
{
    MOCKER(ShmIpcCommand::AppGetLocalSlotId).stubs().will(returnValue(1000));
    uint32_t nid = 0;
    EXPECT_EQ(UBSM_ERR_BUFF, ubsmem_local_nid_query(&nid));
}

TEST_F(UbsmemSecuritiesTest, TestUbsmemLocalNidQueryNull02)
{
    MOCKER(ShmIpcCommand::AppGetLocalSlotId).stubs().will(returnValue(801));
    uint32_t nid = 0;
    EXPECT_EQ(UBSM_ERR_UBSE, ubsmem_local_nid_query(&nid));
}

TEST_F(UbsmemSecuritiesTest, TestUbsmemLocalNidQuery)
{
    MOCKER(ShmIpcCommand::AppGetLocalSlotId).stubs().with(outBound(1u)).will(returnValue(0));
    uint32_t nid = 0;
    EXPECT_EQ(0, ubsmem_local_nid_query(&nid));
    EXPECT_EQ(nid, 1);
}

TEST_F(UbsmemSecuritiesTest, TestubsmemShmemFaultsRegister)
{
    const char *shmFaultRegister = "ubs_mem_shm_fault_register";
    int mockHandle = 0;
    MOCKER(SystemAdapter::DlOpen).stubs().will(returnValue(static_cast<void *>(&mockHandle)));
    MOCKER_CPP(&SystemAdapter::DlSym, void *(*)(void *handle, const char *name))
        .stubs()
        .will(invoke(RegisterFaultMock));

    EXPECT_EQ(0, ubsmem_shmem_faults_register(shmemFaultsFuncStub));
}

TEST_F(UbsmemSecuritiesTest, TestubsmemShmemFaultsRegisterNull)
{
    const char *shmFaultRegister = "ubs_mem_shm_fault_register";
    int mockHandle = 0;
    MOCKER(SystemAdapter::DlOpen).stubs().will(returnValue(static_cast<void *>(&mockHandle)));

    MOCKER_CPP(&SystemAdapter::DlSym, void *(*)(void *handle, const char *name))
        .stubs()
        .will(invoke(RegisterFaultMock));

    EXPECT_EQ(UBSM_ERR_PARAM_INVALID, ubsmem_shmem_faults_register(nullptr));
    UbseMemExecutor::GetInstance().handle = nullptr;
}
} // namespace UT
