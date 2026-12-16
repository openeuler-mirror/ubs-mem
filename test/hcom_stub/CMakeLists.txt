add_library(ubs_mem_hcom_stub STATIC hcom_stub.cpp)
target_include_directories(ubs_mem_hcom_stub PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# Deliberately not installed. Normal builds continue to link the real HCOM library.
