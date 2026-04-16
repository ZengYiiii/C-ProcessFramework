cmake_minimum_required(VERSION 3.15)
project(ProcessFramework C)

# C标准设置 (兼容C99，支持Keil和GCC)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ========================================================================
#  编译选项
# ========================================================================

# GCC编译选项
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wno-unused-parameter
        -ffunction-sections
        -fdata-sections
    )
    # 链接时删除未使用段
    add_link_options(-Wl,--gc-sections)
endif()

# MSVC编译选项
if(CMAKE_C_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/W3)
endif()

# ========================================================================
#  头文件路径
# ========================================================================

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# ========================================================================
#  框架核心库
# ========================================================================

set(PF_CORE_SOURCES
    core/pf_mem.c
    core/pf_process.c
    core/pf_scheduler.c
    core/pf_event.c
    core/pf_param.c
    core/pf_timer.c
)

# 平台适配 (Windows默认，交叉编译时替换)
if(WIN32)
    set(PF_PLATFORM_SOURCES platform/pf_port_win32.c)
else()
    set(PF_PLATFORM_SOURCES platform/pf_port_baremetal.c)
endif()

add_library(pf_core STATIC
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)

# ========================================================================
#  示例程序 (仅PC平台)
# ========================================================================

# LED闪烁示例
add_executable(blink
    examples/basic/blink.c
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)
target_include_directories(blink PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# 按键消抖示例
add_executable(button
    examples/basic/button.c
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)
target_include_directories(button PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# 门监控示例
add_executable(door_monitor
    examples/intermediate/door_monitor.c
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)
target_include_directories(door_monitor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# 定位器主流程示例
add_executable(locator_main
    examples/advanced/locator_main.c
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)
target_include_directories(locator_main PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# 单元测试
add_executable(test_core
    tests/test_core.c
    ${PF_CORE_SOURCES}
    ${PF_PLATFORM_SOURCES}
)
target_include_directories(test_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
)

# ========================================================================
#  交叉编译配置 (ARM Cortex-M)
# ========================================================================

# 使用方法:
#   cmake -DCMAKE_TOOLCHAIN_FILE=toolchain-arm.cmake ..
#
# toolchain-arm.cmake 示例:
#   set(CMAKE_SYSTEM_NAME Generic)
#   set(CMAKE_C_COMPILER arm-none-eabi-gcc)
#   set(CMAKE_C_FLAGS "-mcpu=cortex-m4 -mthumb -O2")
