/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#include "hcom_service.h"

namespace ock::hcom {
UBSHcomService *UBSHcomService::Create(UBSHcomServiceProtocol, const std::string &, const UBSHcomServiceOptions &)
{
    return nullptr;
}

int UBSHcomService::Destroy(const std::string &)
{
    return -ENOSYS;
}

int UBSHcomService::Start()
{
    return -ENOSYS;
}

int UBSHcomService::RegisterMemoryRegion(uintptr_t, uint64_t, UBSHcomRegMemoryRegion &)
{
    return -ENOSYS;
}

int UBSHcomNetMemoryAllocator::Create(UBSHcomNetMemoryAllocatorType, const UBSHcomNetMemoryAllocatorOptions &,
                                      UBSHcomNetMemoryAllocatorPtr &allocator)
{
    allocator.reset();
    return -ENOSYS;
}
} // namespace ock::hcom
