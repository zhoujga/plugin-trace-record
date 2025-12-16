#!/bin/bash

SYSTEM_NAME=Linux
SYSTEM_PROCESSOR=armv8-a

export AR=aarch64-linux-gnu-gcc-ar
export CC=aarch64-linux-gnu-gcc
export AS=$CC
export CXX=aarch64-linux-gnu-g++
export LD=aarch64-linux-gnu-ld
export RANLIB=aarch64-linux-gnu-ranlib
export STRIP=aarch64-linux-gnu-strip

mkdir -p "$1" || exit 1
BUILD_DIR=linux-arm64
rm -rf "$BUILD_DIR"

if [[ $2 == Release ]]; then
(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="ASAN" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    -DCROSSLIB_PATH=/opt/cross-library/linux/arm64-v8a \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1/${PROJECT_NAME}-asan.so" && \
    rm -rf $BUILD_DIR
    ) || exit 1
fi

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    -DCROSSLIB_PATH=/opt/cross-library/linux/arm64-v8a \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
