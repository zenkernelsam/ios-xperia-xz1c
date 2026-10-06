cmake_minimum_required(VERSION 3.22.1)
project(scanner_core_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 引擎源码位于 workspace 内共享的 Dart 包中 (跨平台同一份)
set(ENGINE_NATIVE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../packages/scanner_core_engine/native")

# CONFIGURE_DEPENDS: native/ 下新增 .cpp 必须随构建重新 glob —
# 否则缓存清单漏编译新文件 → 运行时 FFI lookup symbol 缺失,全链静默失败
file(GLOB ENGINE_SOURCES CONFIGURE_DEPENDS "${ENGINE_NATIVE_DIR}/*.cpp")
# 桌面工具(含 main)不属于共享库 — 新增独立 main 的 .cpp 必须加进此名单
list(REMOVE_ITEM ENGINE_SOURCES
    "${ENGINE_NATIVE_DIR}/testbench.cpp"
    "${ENGINE_NATIVE_DIR}/bench.cpp"
    "${ENGINE_NATIVE_DIR}/crop_ppm.cpp")

add_library(scanner_core_engine SHARED ${ENGINE_SOURCES})

target_include_directories(scanner_core_engine PRIVATE ${ENGINE_NATIVE_DIR})

# arm64-v8a 自动启用 NEON (与原版 NEON kernel 对齐)
if(ANDROID_ABI STREQUAL "armeabi-v7a")
  target_compile_options(scanner_core_engine PRIVATE -mfpu=neon)
endif()

target_compile_options(scanner_core_engine PRIVATE
    -O3 -ffast-math -fvisibility=hidden)

find_library(log-lib log)
target_link_libraries(scanner_core_engine ${log-lib})
