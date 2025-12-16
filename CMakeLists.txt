cmake_minimum_required(VERSION 3.15)

project("CN.PIESAT.CROSS.PLUGIN-TRACERECORD")

option(ENABLE_CLANG_TIDY "" OFF)
option(ENABLE_ASAN "" OFF)
option(ENABLE_STRIP "" ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif ()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_VERBOSE_MAKEFILE ON)

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE BOTH)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)

if (${CMAKE_BUILD_TYPE} STREQUAL "ASAN")
    set(ENABLE_ASAN ON)
    set(ENABLE_STRIP OFF)
    set(CMAKE_BUILD_TYPE Debug)
elseif(${CMAKE_BUILD_TYPE} STREQUAL "Debug")
    set(ENABLE_ASAN OFF)
    set(ENABLE_STRIP OFF)
elseif(${CMAKE_BUILD_TYPE} STREQUAL "Profile")
    set(ENABLE_ASAN OFF)
    set(ENABLE_STRIP OFF)
    set(CMAKE_BUILD_TYPE Release)
elseif(${CMAKE_BUILD_TYPE} STREQUAL "Release")
else()
    message(FATAL_ERROR "!!! CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE} is invalid! <Release|Debug|Profile|ASAN>")
endif()
message(STATUS "!!! CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE}")

if(ENABLE_CLANG_TIDY)
    message(STATUS "!!! ${PROJECT_NAME} --> ENABLE CLANG_TIDY")
    set(CMAKE_C_CLANG_TIDY
            clang-tidy-17;
            --config-file=${PROJECT_SOURCE_DIR}/.clang-tidy;
            -p ${CMAKE_BINARY_DIR};
    )
    set(CMAKE_CXX_CLANG_TIDY
            ${CMAKE_C_CLANG_TIDY}
            -extra-arg-before=-stdlib=libc++;
    )
endif()

add_subdirectory(${PROJECT_NAME})
add_subdirectory(demo)
