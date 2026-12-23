/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.

 * ubs-mem is licensed under the Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *      http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 */

#include "RackMem.h"
#include <numaif.h>
#include <securec.h>
#include <sys/mman.h>
#include <list>
#include "ubs_mem_def.h"
#include "BorrowAppMetaMgr.h"
#include "ipc_command.h"
#include "log.h"
#include "rack_mem_fd_map.h"
#include "system_adapter.h"
#include "ubsm_ptracer.h"

namespace ock::mxmd {
using namespace ock::common;
using namespace ock::ubsm;
void *RackMem::MemoryIDUsedByNuma(AppBorrowMetaDesc &desc, const std::vector<uint64_t> &memIds, int64_t numaId,
                                  size_t unitSize, const std::string &name)
{
    if (numaId < 0) {
        DBG_LOGERROR("numaid invalid, numaid is " << numaId);
        return nullptr;
    }
    if (numaId >= static_cast<int64_t>(8 * sizeof(unsigned long))) {
        DBG_LOGERROR("numaid out of range, numaid is " << numaId);
        return nullptr;
    }
    void *mappedMemory = nullptr;
    DBG_LOGINFO("Borrowing memory by numa, name=" << name << ", numa id=" << numaId << ", size=" << desc.GetFileSize()
                                                  << "mem ids");
    TP_TRACE_BEGIN(TP_UBSM_MALLOC_NUMA_MAP);
    mappedMemory = SystemAdapter::MemoryMap(nullptr, desc.GetFileSize(), PROT_READ | PROT_WRITE,
                                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    TP_TRACE_END(TP_UBSM_MALLOC_NUMA_MAP, mappedMemory == nullptr ? -1L : 0L);
    if (mappedMemory == MAP_FAILED) {
        DBG_LOGERROR("mmap failed, size=" << desc.GetFileSize());
        return nullptr;
    }
    int mode = MPOL_PREFERRED;
    unsigned long nodemask[1];
    nodemask[0] = 1UL << numaId;
    unsigned long maxNode = MAX_NUMA_NODE;
    unsigned int flags = 0;
    errno = 0;
    TP_TRACE_BEGIN(TP_UBSM_MALLOC_NUMA_BIND);
    long bindRet = SystemAdapter::MemoryBind(mappedMemory, desc.GetFileSize(), mode, nodemask, maxNode, flags);
    TP_TRACE_END(TP_UBSM_MALLOC_NUMA_BIND, bindRet == 0 ? 0L : 1L);
    if (bindRet == -1) {
        DBG_LOGERROR("Mbind error, error code=" << errno << ", numa id=" << numaId << ", addr=" << mappedMemory
                                                << ", size=" << desc.GetFileSize());
        SystemAdapter::MemoryUnMap(mappedMemory, desc.GetFileSize());
        return nullptr;
    }
    // 存元数据
    desc.UpdateBorrowMetaDesc(memIds, desc.GetFileSize(), true, name);
    auto ret = BorrowAppMetaMgr::GetInstance().AddMeta(mappedMemory, desc);
    DBG_LOGINFO("mem id=" << MemToStr(memIds) << ", numa id=" << numaId << ", ret=" << ret);
    if (BresultFail(ret)) {
        DBG_LOGERROR("Add meta data error code is " << ret);
        SystemAdapter::MemoryUnMap(mappedMemory, desc.GetFileSize());
        return nullptr;
    }

    return mappedMemory;
}

void *RackMem::MemoryIDUsedByFd(AppBorrowMetaDesc &desc, const std::vector<uint64_t> &memIds, size_t unitSize,
                                const std::string &name, uint64_t flags)
{
    // 向上取整后去mmap
    uint64_t mmapCount{};
    uint64_t totalSize{};
    desc.SetUnitSize(unitSize);
    RackMemFdMap::GetInstance().GetActualMapSize(desc.GetFileSize(), unitSize, totalSize, mmapCount);

    if (mmapCount > memIds.size()) {
        DBG_LOGERROR("mmapCount=" << mmapCount << " larger than memIds size=" << memIds.size()
                                  << ", name=" << desc.GetName() << ", unitSize=" << unitSize);
        return nullptr;
    }

    void *mmapAddr = nullptr;
    off_t offset = 0;
    uint32_t ret = 0;
    if ((flags & UBSM_FLAG_MMAP_HUGETLB_PMD) == UBSM_FLAG_MMAP_HUGETLB_PMD) {
        offset |= OBMM_MMAP_FLAG_HUGETLB_PMD;
        TP_TRACE_BEGIN(TP_UBSM_MALLOC_FD_MAP);
        static auto alignment = GetHugeTlbPmdSize();
        ret = RackMemFdMap::ReserveAlignedAddress(totalSize, mmapAddr, alignment);
        TP_TRACE_END(TP_UBSM_MALLOC_FD_MAP, ret);
    } else {
        TP_TRACE_BEGIN(TP_UBSM_MALLOC_FD_MAP);
        ret = RackMemFdMap::GetInstance().FileMapByTotalSize(totalSize, mmapAddr, PROT_WRITE | PROT_READ);
        TP_TRACE_END(TP_UBSM_MALLOC_FD_MAP, ret);
    }
    if (BresultFail(ret)) {
        DBG_LOGERROR("FileMapByTotalSize failed, name is " << desc.GetName() << ", size is " << unitSize);
        return nullptr;
    }
    TP_TRACE_BEGIN(TP_UBSM_MALLOC_FD_BIND);
    for (uint64_t i = 0; i < mmapCount; i++) {
        const int fd = ObmmOpenInternal(memIds[i], 0, O_RDWR);
        DBG_LOGINFO("It is " << i << "th mmap, mem id is " << memIds[i] << ", fd is " << fd);
        if (fd < 0) {
            DBG_LOGERROR("Obmm open error fd is " << fd);
            SystemAdapter::MemoryUnMap(mmapAddr, totalSize);
            desc.CloseAllFd();
            return nullptr;
        }
        desc.AddFd(fd);
        auto startAddr = reinterpret_cast<void *>(reinterpret_cast<uint64_t>(mmapAddr) + i * unitSize);
        ret = RackMemFdMap::GetInstance().MapForEachFd(startAddr, unitSize, fd, PROT_WRITE | PROT_READ,
                                                       MAP_SHARED | MAP_FIXED, offset);
        if (BresultFail(ret)) {
            DBG_LOGERROR("MapForEachFd failed, fd is " << fd << ", ret is " << ret);
            SystemAdapter::MemoryUnMap(mmapAddr, totalSize);
            desc.CloseAllFd();
            return nullptr;
        }
        desc.AddAddr(startAddr);
    }
    TP_TRACE_END(TP_UBSM_MALLOC_FD_BIND, 0);
    // 存元数据
    desc.UpdateBorrowMetaDesc(memIds, totalSize, false, name);
    ret = BorrowAppMetaMgr::GetInstance().AddMeta(mmapAddr, desc);
    DBG_LOGINFO("UpdateBorrowMetaDesc, name=" << name << ", ret=" << ret);
    if (BresultFail(ret)) {
        DBG_LOGERROR("Add meta data error code is " << ret);
        SystemAdapter::MemoryUnMap(mmapAddr, totalSize);
        desc.CloseAllFd();
        return nullptr;
    }
    return mmapAddr;
}

int RackMem::UbsMemMap(size_t size, uint64_t flags, std::shared_ptr<AppMallocMemoryResponse> &response,
                       void *&mappedMemory) const
{
    bool isNuma = ((flags & UBSM_FLAG_MALLOC_WITH_NUMA) == UBSM_FLAG_MALLOC_WITH_NUMA);
    AppBorrowMetaDesc desc(size);
    if (isNuma) {
        mappedMemory = GetInstance().MemoryIDUsedByNuma(desc, response->memIds_, response->numaId_, response->unitSize_,
                                                        response->name_);
    } else {
        if (response->memIds_.empty()) {
            DBG_LOGERROR("MemIds is empty, malloc size=" << size);
            return MXM_ERR_PARAM_INVALID;
        }
        mappedMemory =
            GetInstance().MemoryIDUsedByFd(desc, response->memIds_, response->unitSize_, response->name_, flags);
    }
    if (mappedMemory == nullptr) {
        DBG_LOGERROR("Lease memory map failed, flags=" << flags);
        auto ret = IpcCommand::AppFreeMemory(desc.GetRegionName(), response->name_, response->memIds_);
        if (ret != 0) {
            DBG_LOGERROR("Failed to free memory, name=" << response->name_ << ", ret=" << ret);
        }
        return MXM_ERR_MMAP_VA_FAILED;
    }
    return MXM_OK;
}

int RackMem::UbsMemMalloc(std::string &region, size_t size, PerfLevel level, uint64_t flags, void **local_ptr) const
{
    AppBorrowMetaDesc desc(size, region);
    bool isNuma = ((flags & UBSM_FLAG_MALLOC_WITH_NUMA) == UBSM_FLAG_MALLOC_WITH_NUMA);
    auto request = std::make_shared<AppMallocMemoryRequest>(size, level, isNuma, region);
    auto response = std::make_shared<AppMallocMemoryResponse>();
    if (request == nullptr || response == nullptr) {
        DBG_LOGERROR("request or response is nullptr, size=" << size << ", flags=" << flags);
        return MXM_ERR_PARAM_INVALID;
    }
    DBG_LOGINFO("UbsMemMalloc, region name=" << region << ", size=" << size << " flags=" << flags);
    TP_TRACE_BEGIN(TP_UBSM_MALLOC_IPC_REQUEST);
    const uint32_t hr = IpcCommand::AppMallocMemory(request, response);
    TP_TRACE_END(TP_UBSM_MALLOC_IPC_REQUEST, hr);
    if (hr != MXM_OK) {
        DBG_LOGERROR("AppMallocMemory failed, ret=" << hr << ", region=" << region);
        return hr;
    }
    DBG_LOGINFO("AppMallocMemory success, region name=" << region << ", size=" << size << " flags=" << flags);
    void *mappedMemory = nullptr;
    auto ret = UbsMemMap(size, flags, response, mappedMemory);
    if (ret != MXM_OK) {
        DBG_LOGERROR("UbsMemMap failed, ret=" << ret);
        return ret;
    }
    DBG_LOGINFO("UbsMemMalloc success, size=" << size << " flags=" << flags << ", name=" << response->name_);
    *local_ptr = mappedMemory;
    return MXM_OK;
}

int RackMem::UbsMemMallocWithLoc(const ubs_mem_location_t *src_loc, size_t size, uint64_t flags, void **local_ptr) const
{
    if (src_loc == nullptr || local_ptr == nullptr) {
        DBG_LOGERROR("src_loc or local_ptr is nullptr, size=" << size << ", flags=" << flags);
        return MXM_ERR_PARAM_INVALID;
    }

    bool isNuma = ((flags & UBSM_FLAG_MALLOC_WITH_NUMA) == UBSM_FLAG_MALLOC_WITH_NUMA);
    auto request = std::make_shared<AppMallocMemoryWithLocRequest>(size, isNuma, src_loc->slot_id, src_loc->socket_id,
                                                                   src_loc->numa_id, src_loc->port_id);
    auto response = std::make_shared<AppMallocMemoryResponse>();
    if (request == nullptr || response == nullptr) {
        DBG_LOGERROR("request or response is nullptr, size=" << size << ", flags=" << flags);
        return MXM_ERR_PARAM_INVALID;
    }
    DBG_LOGINFO("UbsMemMallocWithLoc, size=" << size << " flags=" << flags << ", location slotId=" << src_loc->slot_id
                                             << ", socketId=" << src_loc->socket_id << ", numaId=" << src_loc->numa_id
                                             << ", portId=" << src_loc->port_id << ", isNuma=" << isNuma);
    TP_TRACE_BEGIN(TP_UBSM_MALLOC_LOC_IPC_REQUEST);
    auto hr = IpcCommand::AppMallocMemoryWithLoc(request, response);
    TP_TRACE_END(TP_UBSM_MALLOC_LOC_IPC_REQUEST, hr);
    if (hr != MXM_OK) {
        DBG_LOGERROR("AppMallocMemoryWithLoc failed, ret=" << hr);
        return hr;
    }
    DBG_LOGINFO("AppMallocMemoryWithLoc success, size=" << size << " flags=" << flags);
    void *mappedMemory = nullptr;
    auto ret = UbsMemMap(size, flags, response, mappedMemory);
    if (ret != MXM_OK) {
        DBG_LOGERROR("UbsMemMap failed, ret=" << ret);
        return ret;
    }
    DBG_LOGINFO("UbsMemMallocWithLoc success, size=" << size << " flags=" << flags << ", name=" << response->name_);
    *local_ptr = mappedMemory;
    return MXM_OK;
}

static uint32_t MapLeasePart(void *base, size_t length, const AppMallocMemoryResponse &part, AppBorrowMetaDesc &desc)
{
    if (part.errCode_ != MXM_OK || part.isNuma_ || part.name_.empty() || part.unitSize_ == 0 ||
        part.unitSize_ % getpagesize() != 0 || part.memIds_.size() != 1 + (length - 1) / part.unitSize_) {
        DBG_LOGERROR("Invalid lease mapping response, name="
                     << part.name_ << ", ret=" << part.errCode_ << ", numa=" << part.isNuma_ << ", length=" << length
                     << ", unitSize=" << part.unitSize_ << ", memIdCount=" << part.memIds_.size());
        return MXM_ERR_UBSE_INNER;
    }
    auto target = static_cast<char *>(base);
    for (auto id : part.memIds_) {
        const int fd = ObmmOpenInternal(id, 0, O_RDWR);
        if (fd < 0) {
            DBG_LOGERROR("Opening lease device failed, name=" << part.name_ << ", memId=" << id << ", fd=" << fd);
            return MXM_ERR_MMAP_VA_FAILED;
        }
        const auto saveRet = RunSdkOperation("Save lease file descriptor", [&] {
            desc.AddFd(fd);
            return MXM_OK;
        });
        if (saveRet != MXM_OK) {
            if (SystemAdapter::Close(fd) != 0) {
                DBG_LOGWARN("Closing untracked lease fd failed, name=" << part.name_ << ", errno=" << errno);
            }
            return saveRet;
        }
        // The last device may be larger than the requested share. Never overwrite the next member.
        const auto bytes = std::min(length, part.unitSize_);
        auto ret = RackMemFdMap::GetInstance().MapForEachFd(target, bytes, fd, PROT_READ | PROT_WRITE,
                                                            MAP_SHARED | MAP_FIXED, 0);
        if (ret != MXM_OK) {
            DBG_LOGERROR("Mapping lease device failed, memId=" << id << ", size=" << bytes << ", ret=" << ret);
            return ret;
        }
        target += bytes;
        length -= bytes;
    }
    return MXM_OK;
}

static uint32_t MapLeasePool(const MultiLeaseRequest &request, const MultiLeaseResponse &response, void *base,
                             AppBorrowMetaDesc &desc)
{
    if (response.members.size() != request.providers.provider_count) {
        DBG_LOGERROR("Lease member count mismatch, expected=" << request.providers.provider_count
                                                              << ", received=" << response.members.size());
        return MXM_ERR_UBSE_INNER;
    }
    size_t offset = 0;
    for (uint32_t i = 0; i < response.members.size(); ++i) {
        const auto &part = response.members[i];
        const auto length = request.MemberSize(i);
        const auto ret = MapLeasePart(static_cast<char *>(base) + offset, length, part, desc);
        if (ret != MXM_OK) {
            DBG_LOGERROR("Mapping lease member failed, index="
                         << i << ", name=" << part.name_
                         << ", slotId=" << request.providers.providers[i].location.slot_id
                         << ", socketId=" << request.providers.providers[i].location.socket_id << ", size=" << length
                         << ", ret=" << ret);
            return ret;
        }
        desc.members.push_back({part.name_, part.memIds_});
        offset += length;
    }
    desc.UpdateBorrowMetaDesc({}, request.size, false, response.members.front().name_);
    return BorrowAppMetaMgr::GetInstance().AddMeta(base, desc);
}

static uint32_t ReleaseLeaseMember(const std::string &name, const std::vector<mem_id> &ids)
{
    // Convert an IPC exception for just this member so the caller can save progress and retry it.
    return RunSdkOperation("Release lease member", [&]() -> uint32_t {
        const auto ret = IpcCommand::AppFreeMemory("default", name, ids);
        if (ret == MXM_ERR_LEASE_NOT_FOUND) {
            return MXM_OK;
        }
        if (ret != MXM_OK) {
            DBG_LOGERROR("Releasing lease member failed, name=" << name << ", ret=" << ret);
        }
        return ret;
    });
}

// A failed allocation has no application handle. Keep the response until every member is returned.
// Splice preallocated nodes so that a failed mapping never needs memory to queue its cleanup.
static void RetryLeaseRollback(std::list<MultiLeaseResponse> work = {})
{
    static std::mutex mutex;
    static std::list<MultiLeaseResponse> pending;
    {
        std::lock_guard<std::mutex> guard(mutex);
        work.splice(work.end(), pending);
    }
    for (auto &pool : work) {
        bool failed = false;
        for (auto &part : pool.members) {
            if (part.name_.empty()) {
                continue;
            }
            const auto ret = ReleaseLeaseMember(part.name_, part.memIds_);
            if (ret == MXM_OK) {
                part.name_.clear();
            } else {
                failed = true;
                DBG_LOGWARN("Deferring lease rollback, name=" << part.name_ << ", ret=" << ret);
            }
        }
        if (!failed) {
            pool.members.clear();
        }
    }
    work.remove_if([](const auto &pool) { return pool.members.empty(); });
    if (!work.empty()) {
        std::lock_guard<std::mutex> guard(mutex);
        pending.splice(pending.end(), work);
    }
}

uint32_t RackMem::UbsMemMallocMulti(MultiLeaseRequest &request, void **localPtr)
{
    RetryLeaseRollback();
    std::list<MultiLeaseResponse> rollback(1);
    auto &response = rollback.front();
    AppBorrowMetaDesc desc(request.size);
    const auto ipcRet = IpcCommand::AppMallocMulti(request, response);
    if (ipcRet != MXM_OK) {
        DBG_LOGERROR("Requesting multi-provider lease failed, count=" << request.providers.provider_count << ", size="
                                                                      << request.size << ", ret=" << ipcRet);
        return ipcRet;
    }
    void *base = MAP_FAILED;
    const auto ret = RunSdkOperation("Map multi-provider lease", [&]() -> uint32_t {
        base = SystemAdapter::MemoryMap(nullptr, request.size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (base == MAP_FAILED) {
            DBG_LOGERROR("Reserving lease address range failed, size=" << request.size << ", errno=" << errno);
            return MXM_ERR_MMAP_VA_FAILED;
        }
        return MapLeasePool(request, response, base, desc);
    });
    if (ret == MXM_OK) {
        *localPtr = base;
        return MXM_OK;
    }
    if (base != MAP_FAILED) {
        if (SystemAdapter::MemoryUnMap(base, request.size) != 0) {
            DBG_LOGWARN("Lease rollback unmap failed, size=" << request.size << ", errno=" << errno);
        }
        desc.CloseAllFd();
    }
    RetryLeaseRollback(std::move(rollback));
    return ret;
}

static uint32_t FreeLeasePool(void *ptr, const std::string &expectedName)
{
    static std::mutex releaseMutex;
    std::lock_guard<std::mutex> guard(releaseMutex);
    auto &manager = BorrowAppMetaMgr::GetInstance();
    AppBorrowMetaDesc desc;
    const auto lookup = manager.GetMeta(ptr, desc);
    if (lookup != MXM_OK || desc.GetName() != expectedName || desc.members.empty()) {
        DBG_LOGERROR("Invalid lease release record, name=" << expectedName << ", ret=" << lookup);
        if (lookup == MXM_ERR_MALLOC_FAIL) {
            return lookup;
        }
        return MXM_ERR_PARAM_INVALID;
    }
    const auto size = desc.GetActualMapFileSize();
    if (!desc.GetHasUnmapped()) {
        // Retain the address as a retry key until every remote lease has been returned.
        if (SystemAdapter::MemoryMap(ptr, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != ptr) {
            DBG_LOGERROR("Protecting lease range for release failed, name=" << expectedName << ", errno=" << errno);
            return MXM_ERR_MMAP_VA_FAILED;
        }
        // Retire the stored descriptors without allocating before close can make their numbers reusable.
        const auto saved = manager.MarkUnmapped(ptr);
        if (saved != MXM_OK) {
            return saved;
        }
        desc.CloseAllFd();
        desc.MarkUnmapped();
    }
    uint32_t error = MXM_OK;
    for (auto &part : desc.members) {
        if (part.name.empty()) {
            continue;
        }
        const auto ret = ReleaseLeaseMember(part.name, part.ids);
        if (ret == MXM_OK) {
            part.name.clear();
        } else if (error == MXM_OK) {
            error = ret;
        }
    }
    const auto saved = manager.UpdateMeta(ptr, desc);
    if (saved != MXM_OK) {
        return saved;
    }
    if (error != MXM_OK) {
        return error;
    }
    // Remove the lookup key before the kernel can reuse this address for a new mapping.
    const auto ret = manager.RemoveMeta(ptr);
    if (ret != MXM_OK) {
        return ret;
    }
    if (SystemAdapter::MemoryUnMap(ptr, size) != 0) {
        DBG_LOGERROR("Releasing lease address range failed, name=" << expectedName << ", errno=" << errno);
        const auto restored = manager.AddMeta(ptr, desc);
        return restored == MXM_OK ? static_cast<uint32_t>(MXM_ERR_MMAP_VA_FAILED) : restored;
    }
    return MXM_OK;
}

uint32_t RackMem::UbsMemFree(void *ptr)
{
    if (ptr == nullptr) {
        DBG_LOGERROR("ptr is nullptr.");
        return MXM_ERR_PARAM_INVALID;
    }
    RetryLeaseRollback();
    DBG_LOGINFO("Start to get borrow meta.");
    AppBorrowMetaDesc metaDesc(0);
    auto getMeta = BorrowAppMetaMgr::GetInstance().GetMeta(ptr, metaDesc);
    if (BresultFail(getMeta)) {
        DBG_LOGERROR("Lease metadata lookup failed, ret=" << getMeta);
        return getMeta == MXM_ERR_MALLOC_FAIL ? getMeta : static_cast<uint32_t>(MXM_ERR_PARAM_INVALID);
    }
    if (!metaDesc.members.empty()) {
        return FreeLeasePool(ptr, metaDesc.GetName());
    }
    DBG_LOGINFO("UbsMemFree Start, name=" << metaDesc.GetName());
    if (metaDesc.GetIsNuma() == false) {
        TP_TRACE_BEGIN(TP_UBSM_FREE_FD_UNMMAP);
        if (SystemAdapter::MemoryMap(ptr, metaDesc.GetActualMapFileSize(), PROT_NONE,
                                     MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0L) != ptr) {
            DBG_LOGWARN("Failed to lock memory, error string=" << strerror(errno));
        }
        TP_TRACE_END(TP_UBSM_FREE_FD_UNMMAP, 0UL);
        TP_TRACE_BEGIN(TP_UBSM_FREE_FD_CLOSE);
        metaDesc.CloseAllFd();
        BorrowAppMetaMgr::GetInstance().UpdateMeta(ptr, metaDesc);
        TP_TRACE_END(TP_UBSM_FREE_FD_CLOSE, 0UL);
    }

    TP_TRACE_BEGIN(TP_UBSM_FREE_IPC_REQUEST);
    auto ret2 = IpcCommand::AppFreeMemory(metaDesc.GetRegionName(), metaDesc.GetName(), metaDesc.GetMemIds());
    TP_TRACE_END(TP_UBSM_FREE_IPC_REQUEST, ret2);
    if (BresultFail(ret2)) {
        DBG_LOGERROR("Failed to free memory, memid=" << metaDesc.GetMinMemId() << ", name=" << metaDesc.GetName()
                                                     << ", error=" << ret2);
    } else {
        TP_TRACE_BEGIN(TP_UBSM_FREE_NUMA_UNMMAP);
        SystemAdapter::MemoryUnMap(ptr, metaDesc.GetActualMapFileSize());
        TP_TRACE_END(TP_UBSM_FREE_NUMA_UNMMAP, 0L);
        if (BresultFail(BorrowAppMetaMgr::GetInstance().RemoveMeta(ptr))) {
            DBG_LOGWARN("Failed to remove meta, name= " << metaDesc.GetName());
        }
    }

    DBG_LOGINFO("UbsMemFree end. ret is " << ret2);
    return ret2;
}

uint32_t RackMem::RackMemLookupClusterStatistic(ubsmem_cluster_info_t *info)
{
    uint32_t hresult = IpcCommand::IpcRackMemLookupClusterStatistic(info);
    if (BresultFail(hresult)) {
        DBG_LOGERROR("RackMemLookupClusterStatistic fail, res is " << hresult);
        return hresult;
    }
    return UBSM_OK;
}

std::pair<int32_t, std::vector<std::string>> RackMem::QueryLeaseRecord()
{
    std::vector<std::string> result;
    auto hr = IpcCommand::AppQueryLeaseRecord(result);
    if (BresultFail(hr)) {
        DBG_LOGERROR("QueryLeaseRecord fail, res is " << hr);
        return std::make_pair(hr, result);
    }
    return std::make_pair(HOK, result);
}

uint32_t RackMem::ForceFreeCachedMemory()
{
    auto hr = IpcCommand::AppForceFreeCachedMemory();
    if (BresultFail(hr)) {
        DBG_LOGERROR("QueryLeaseRecord fail, res is " << hr);
        return hr;
    }
    return HOK;
}

} // namespace ock::mxmd
// ock
