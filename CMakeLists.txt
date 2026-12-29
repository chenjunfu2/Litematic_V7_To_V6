cmake_minimum_required(VERSION 3.15)
project(Litematic_V7_To_V6)

#禁用存在回归 Bug 的 Clang 21.x
#Clang 21.x 存在 lambda / NTTP / consteval 交互的严重回归 Bug
#（2026 年 10 月修复，LLVM PR #232458、#230513）。
#本项目大量使用相关特性，因此在配置阶段直接拒绝。
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "21"
       AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS "22")
        message(FATAL_ERROR
            "Clang 21.x is forbidden: known regression bug in "
            "lambda / NTTP / consteval handling "
            "(fixed upstream Oct 2026, LLVM PR #232458 & #230513). "
            "Detected compiler: ${CMAKE_CXX_COMPILER_ID} "
            "${CMAKE_CXX_COMPILER_VERSION}. "
            "Please use Clang <= 20.x, or >= 22 once verified."
        )
    endif()
endif()

#全局 C++/C 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD_REQUIRED ON)

#公共编译选项
if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

#公共编译定义
add_definitions(-D_CONSOLE -DUNICODE -D_UNICODE)

#不同配置下的定义
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -D_DEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DNDEBUG")

#平台检测
if(WIN32)
    set(PLATFORM_NAME "Windows")
    add_definitions(-DPLATFORM_WINDOWS=1)
elseif(APPLE)
    set(PLATFORM_NAME "Apple")
    add_definitions(-DPLATFORM_APPLE=1)
    if(IOS)
        add_definitions(-DPLATFORM_IOS=1)
    else()
        add_definitions(-DPLATFORM_MACOS=1)
    endif()
elseif(ANDROID)
    set(PLATFORM_NAME "Android")
    add_definitions(-DPLATFORM_ANDROID=1)
elseif(UNIX AND NOT APPLE)
    set(PLATFORM_NAME "Linux")
    add_definitions(-DPLATFORM_LINUX=1)
else()
    set(PLATFORM_NAME "Unknown")
    add_definitions(-DPLATFORM_UNKNOWN=1)
endif()

#架构检测
if(CMAKE_SYSTEM_PROCESSOR MATCHES "(x86_64|AMD64|x64)")
    set(ARCH_NAME "x64")
    add_definitions(-DARCH_X64=1)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "(i386|i686|x86)")
    set(ARCH_NAME "x86")
    add_definitions(-DARCH_X86=1)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "(aarch64|arm64)")
    set(ARCH_NAME "arm64")
    add_definitions(-DARCH_ARM64=1)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
    set(ARCH_NAME "arm")
    add_definitions(-DARCH_ARM=1)
else()
    set(ARCH_NAME "unknown")
    add_definitions(-DARCH_UNKNOWN=1)
endif()

#Github Workflow检测
if(DEFINED ENV{GITHUB_ACTIONS})
    message(STATUS "Building in GitHub Actions")
    add_definitions(-DGITHUB_ACTIONS)
endif()

#静态链接宏定义
macro(set_release_static_link target)
    if(MSVC)
        set_property(TARGET ${target} PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:DebugDLL>"
        )
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_link_options(${target} PRIVATE
            $<$<CONFIG:Release>:-static-libstdc++>
            $<$<CONFIG:Release>:-static-libgcc>
        )
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_link_options(${target} PRIVATE
            $<$<CONFIG:Release>:-static-libstdc++>
            $<$<CONFIG:Release>:-static-libgcc>
        )
    endif()
endmacro()

#添加IPO/LTO优化
include(CheckIPOSupported)
check_ipo_supported(RESULT _ipo_ok LANGUAGES C CXX)
if(_ipo_ok)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()

#添加库
add_subdirectory(Dependencies/xxhash)
add_subdirectory(Dependencies/zlib)

#公共库变量（方便复用）
set(COMMON_LIBS xxhash zlib)

#全局头文件目录
include_directories(
    ${CMAKE_SOURCE_DIR}/Dependencies/zlib
    ${CMAKE_SOURCE_DIR}/Dependencies/xxhash
    ${CMAKE_SOURCE_DIR}/Dependencies/
)

#添加项目
add_subdirectory(Litematic_V7_To_V6)
add_subdirectory(NBT_Compare)
add_subdirectory(NBT_Print)
