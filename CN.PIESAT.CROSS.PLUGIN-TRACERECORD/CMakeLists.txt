cmake_minimum_required(VERSION 3.15)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)

set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE NEVER)

set(LIBRARY_NAME ${PROJECT_NAME})
add_library(${LIBRARY_NAME} SHARED)
execute_process(COMMAND git describe --tags --always --long --dirty=-dev OUTPUT_VARIABLE libVersion OUTPUT_STRIP_TRAILING_WHITESPACE)

set(CMAKE_SHARED_LIBRARY_PREFIX "")

if(ENABLE_ASAN)
    set(CMAKE_BUILD_TYPE ASAN)
    message(STATUS "!!! ${LIBRARY_NAME} --> ENABLE ASAN")
    target_compile_options(${LIBRARY_NAME} PRIVATE -fsanitize=address,undefined -fno-sanitize=vptr -fsanitize-address-use-after-scope)
    target_link_options(${LIBRARY_NAME} PRIVATE -fsanitize=address,undefined)
elseif(ENABLE_LSAN)
    set(CMAKE_BUILD_TYPE LSAN)
    message(STATUS "!!! ${LIBRARY_NAME} --> ENABLE LSAN")
    target_compile_options(${LIBRARY_NAME} PRIVATE -fsanitize=leak)
    target_link_options(${LIBRARY_NAME} PRIVATE -fsanitize=leak)
elseif(ENABLE_TSAN)
    set(CMAKE_BUILD_TYPE TSAN)
    message(STATUS "!!! ${LIBRARY_NAME} --> ENABLE TSAN")
    target_compile_options(${LIBRARY_NAME} PRIVATE -fsanitize=thread)
    target_link_options(${LIBRARY_NAME} PRIVATE -fsanitize=thread)
elseif(ENABLE_UBSAN)
    set(CMAKE_BUILD_TYPE USAN)
    message(STATUS "!!! ${LIBRARY_NAME} --> ENABLE UBSAN")
    target_compile_options(${LIBRARY_NAME} PRIVATE -fsanitize=undefined -fno-sanitize-recover)
    target_link_options(${LIBRARY_NAME} PRIVATE -fsanitize=undefined)
elseif(ENABLE_MSAN)
    set(CMAKE_BUILD_TYPE MSAN)
    message(STATUS "!!! ${LIBRARY_NAME} --> ENABLE MSAN")
    target_compile_options(${LIBRARY_NAME} PRIVATE -fsanitize=memory -fsanitize-memory-track-origins)
    target_link_options(${LIBRARY_NAME} PRIVATE -fsanitize=memory)
endif()

if(ENABLE_STRIP)
    target_link_options(${LIBRARY_NAME} PRIVATE LINKER:--strip-all)
else()
    message(STATUS "!!! ${LIBRARY_NAME} --> DISABLE STRIP")
endif()

### compile & link options
set_target_properties(${LIBRARY_NAME} PROPERTIES C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden)
target_compile_definitions(${LIBRARY_NAME} PRIVATE GIT_VERSION=PIEVER/${LIBRARY_NAME}/${libVersion} SPDLOG_FMT_EXTERNAL=ON)
target_compile_options(${LIBRARY_NAME} PRIVATE
        -fPIC -Wall
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Debug>:-g -funwind-tables -fno-omit-frame-pointer>
)
target_link_options(${LIBRARY_NAME} PRIVATE
        LINKER:-Bsymbolic,-Bsymbolic-functions,--exclude-libs,ALL
)

### crosslib prefix
set(CROSSLIB_PATH /opt/cross-library/linux/x86_64 CACHE STRING "linux-x86_64")
set(CROSSLIB_PREFIX ${CROSSLIB_PATH})
### crosslib config: pkg-config
set(ENV{PKG_CONFIG_PATH} ${CROSSLIB_PREFIX}/lib/pkgconfig)
set(PKG_CONFIG_USE_CMAKE_PREFIX_PATH FALSE)
find_package(PkgConfig REQUIRED)
### crosslib config: find_package
list(APPEND CMAKE_PREFIX_PATH ${CROSSLIB_PREFIX}/lib/cmake)
### crosslib config: find_library
target_include_directories(${LIBRARY_NAME} PRIVATE ${CROSSLIB_PREFIX}/include)
target_link_directories(${LIBRARY_NAME} PRIVATE ${CROSSLIB_PREFIX}/lib)

### libs & header
###### thread library
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
###### pkg-config case
pkg_search_module(libzmq REQUIRED libzmq)
pkg_search_module(fmt REQUIRED fmt)
pkg_search_module(sqlite3 REQUIRED sqlite3)
pkg_search_module(libcrypto REQUIRED libcrypto)
###### find_package case
find_package(spdlog REQUIRED)
###### find_library case
find_library(lua liblua.a PATHS ${CROSSLIB_PREFIX}/lib NO_DEFAULT_PATH REQUIRED)

target_include_directories(${LIBRARY_NAME} PRIVATE
        ${spdlog_INCLUDE_DIRS}
        ${fmt_INCLUDE_DIRS}
        ${sqlite3_INCLUDE_DIRS}
)

target_link_libraries(${LIBRARY_NAME} PRIVATE
        ${sqlite3_STATIC_LIBRARIES}
        ${spdlog_STATIC_LIBRARIES}
        ${fmt_STATIC_LIBRARIES}
        ${libzmq_STATIC_LIBRARIES}
        ${libcrypto_STATIC_LIBRARIES}
        ${lua}
        Threads::Threads
)

### source
target_sources(${LIBRARY_NAME} PRIVATE
        src/plugin-trace-record.cpp
)

