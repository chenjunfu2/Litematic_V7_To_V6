cmake_minimum_required(VERSION 3.15)
project(Litematic_V7_To_V6 LANGUAGES CXX)

add_executable(Litematic_V7_To_V6
    main.cpp
    LitematicFileConversion.cpp
    conversion_core/LitematicConversion.cpp
    platform/LaunchDetector.cpp
    platform/Charset.cpp
)

if(WIN32)
    enable_language(RC)
    target_sources(Litematic_V7_To_V6 PRIVATE Resource.rc)
    target_include_directories(Litematic_V7_To_V6 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

if(MINGW)
    # wmain的mingw定义，只在链接阶段选择宽字符启动代码
    target_link_options(Litematic_V7_To_V6 PRIVATE -municode)
endif()

set(RELEASE_VERSION_TAG "" CACHE STRING "Embedded tool version; empty omits the macro")
set(RELEASE_COMMIT_HASH "" CACHE STRING "Embedded commit hash; empty omits the macro")

if(NOT "${RELEASE_VERSION_TAG}" STREQUAL "")
    target_compile_definitions(Litematic_V7_To_V6 PRIVATE
        L7T6_TOOL_VERSION="${RELEASE_VERSION_TAG}"
    )
endif()

if(NOT "${RELEASE_COMMIT_HASH}" STREQUAL "")
    target_compile_definitions(Litematic_V7_To_V6 PRIVATE
        L7T6_TOOL_COMMIT_HASH="${RELEASE_COMMIT_HASH}"
    )
endif()

set_release_static_link(Litematic_V7_To_V6)

target_link_libraries(Litematic_V7_To_V6
    PUBLIC
        ${COMMON_LIBS}
)

install(TARGETS Litematic_V7_To_V6 RUNTIME DESTINATION .)
