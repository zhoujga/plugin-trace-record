#!/bin/bash

SYSTEM_NAME=Linux
SYSTEM_PROCESSOR=armv7-a

export AR=arm-linux-gnueabi-ar
export CC=arm-linux-gnueabi-gcc
export AS=$CC
export CXX=arm-linux-gnueabi-g++
export LD=arm-linux-gnueabi-ld
export RANLIB=arm-linux-gnueabi-ranlib
export STRIP=arm-linux-gnueabi-strip

mkdir -p "$1" || exit 1
BUILD_DIR=linux-arm32
rm -rf "$BUILD_DIR"

if [[ $2 == Release ]]; then
(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="ASAN" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    -DCROSSLIB_PATH=/opt/cross-library/linux/armeabi-v7a \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1/${PROJECT_NAME}-asan.so" && \
    rm -rf $BUILD_DIR
    ) || exit 1
fi

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    -DCROSSLIB_PATH=/opt/cross-library/linux/armeabi-v7a \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
