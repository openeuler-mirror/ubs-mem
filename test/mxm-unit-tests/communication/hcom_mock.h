/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * ubs-mem is licensed under the Mulan PSL v2.
 */
#ifndef UBSM_TEST_HCOM_MOCK_H
#define UBSM_TEST_HCOM_MOCK_H

#include <mockcpp/mockcpp.hpp>
#include "hcom_service_c.h"

namespace UT {

// Explicit success behavior for lifecycle tests. The link stubs fail by default,
// and transport operations remain unstubbed so no test silently sends real traffic.
inline void MockHcomService()
{
    ubs_hcom_service service = 1;
    ubs_hcom_memory_allocator allocator = 2;
    ubs_hcom_memory_region region = 3;
    ubs_hcom_mr_info regionInfo{};
    regionInfo.lKey.keys[0] = 4;
    MOCKER(ubs_hcom_service_create).stubs().with(any(), any(), any(), outBoundP(&service)).will(returnValue(0));
    MOCKER(ubs_hcom_service_destroy).stubs().will(returnValue(0));
    MOCKER(ubs_hcom_service_bind).stubs().will(returnValue(0));
    MOCKER(ubs_hcom_service_start).stubs().will(returnValue(0));
    MOCKER(ubs_hcom_mem_allocator_create).stubs().with(any(), any(), outBoundP(&allocator)).will(returnValue(0));
    MOCKER(ubs_hcom_mem_allocator_destroy).stubs().will(returnValue(0));
    MOCKER(ubs_hcom_mem_allocator_set_mr_key).stubs().will(returnValue(0));
    MOCKER(ubs_hcom_service_register_assign_memory_region)
        .stubs()
        .with(any(), any(), any(), outBoundP(&region))
        .will(returnValue(0));
    MOCKER(ubs_hcom_service_get_memory_region_info).stubs().with(any(), outBoundP(&regionInfo)).will(returnValue(0));
    MOCKER(ubs_hcom_service_destroy_memory_region).stubs().will(returnValue(0));
}

} // namespace UT
#endif
