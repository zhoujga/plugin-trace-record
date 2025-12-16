cmake_minimum_required(VERSION 3.15)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)

set(CMAKE_INSTALL_RPATH "\${ORIGIN}" "\${ORIGIN}/../${PROJECT_NAME}")

set(EXECUTABLE_NAME "demo")
add_executable(${EXECUTABLE_NAME})

if(ENABLE_ASAN)
    set(CMAKE_BUILD_TYPE ASAN)
    message(STATUS "!!! ${EXECUTABLE_NAME} --> ENABLE ASAN")
    target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=address -fsanitize-address-use-after-scope -fno-omit-frame-pointer -funwind-tables -static-libasan -g)
    target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=address)
elseif(ENABLE_LSAN)
    set(CMAKE_BUILD_TYPE LSAN)
    message(STATUS "!!! ${EXECUTABLE_NAME} --> ENABLE LSAN")
    target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=leak -funwind-tables -static-libasan -g)
    target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=leak)
elseif(ENABLE_TSAN)
    set(CMAKE_BUILD_TYPE TSAN)
    message(STATUS "!!! ${EXECUTABLE_NAME} --> ENABLE TSAN")
    target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=thread -funwind-tables -static-libasan -g)
    target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=thread)
elseif(ENABLE_UBSAN)
    set(CMAKE_BUILD_TYPE USAN)
    message(STATUS "!!! ${EXECUTABLE_NAME} --> ENABLE UBSAN")
    target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=undefined -fno-sanitize-recover -funwind-tables -static-libasan -g)
    target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=undefined)
elseif(ENABLE_MSAN)
    set(CMAKE_BUILD_TYPE MSAN)
    message(STATUS "!!! ${EXECUTABLE_NAME} --> ENABLE MSAN")
    target_compile_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=memory -fsanitize-memory-track-origins -funwind-tables -static-libasan -g)
    target_link_options(${EXECUTABLE_NAME} PRIVATE -fsanitize=memory)
endif()

if(ENABLE_STRIP)
    target_link_options(${EXECUTABLE_NAME} PRIVATE LINKER:--strip-all,--exclude-libs,ALL)
else()
    message(STATUS "!!! ${EXECUTABLE_NAME} --> DISABLE STRIP")
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

target_link_directories(${EXECUTABLE_NAME} PRIVATE ${PROJECT_BINARY_DIR}/${PROJECT_NAME})
target_link_libraries(${EXECUTABLE_NAME} PRIVATE Threads::Threads ${PROJECT_NAME})

target_include_directories(${EXECUTABLE_NAME} PRIVATE
    ${PROJECT_SOURCE_DIR}/${PROJECT_NAME}
)

target_sources(${EXECUTABLE_NAME} PRIVATE
    demo.cpp
)

