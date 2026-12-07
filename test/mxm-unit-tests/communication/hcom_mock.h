/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_MOCK_H
#define UBSM_TEST_HCOM_MOCK_H
#include <mockcpp/mockcpp.hpp>
#include "hcom_service.h"

namespace UT {
inline void MockHcomService()
{
#ifdef UBSM_TEST_HCOM_STUB
    using namespace ock::hcom;
    static UBSHcomService service;
    MOCKER(UBSHcomService::Create).stubs().will(returnValue(&service));
    MOCKER(UBSHcomService::Destroy).stubs().will(returnValue(0));
    MOCKER_CPP(&UBSHcomService::Start, int (*)()).stubs().will(returnValue(0));
    MOCKER_CPP(&UBSHcomService::RegisterMemoryRegion, int (*)(uintptr_t, uint64_t, UBSHcomRegMemoryRegion &))
        .stubs()
        .will(returnValue(0));
    MOCKER(UBSHcomNetMemoryAllocator::Create)
        .stubs()
        .will(invoke(+[](UBSHcomNetMemoryAllocatorType, const UBSHcomNetMemoryAllocatorOptions &,
                         UBSHcomNetMemoryAllocatorPtr &allocator) {
            allocator = std::make_shared<UBSHcomNetMemoryAllocator>();
            return 0;
        }));
#endif
}
} // namespace UT
#endif
