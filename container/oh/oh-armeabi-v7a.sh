#!/bin/bash

SYSTEM_NAME=Linux
SYSTEM_PROCESSOR=armv7-a

OHNATIVE=/opt/ohsdk/9/native/
TOOLCHAIN=$OHNATIVE/llvm
export PATH=$TOOLCHAIN/bin:$PATH

export AR=llvm-ar
export CC=clang
export AS=$CC
export CXX=clang++
export LD=lld
export RANLIB=llvm-ranlib
export STRIP=llvm-strip

mkdir -p "$1" || exit 1
BUILD_DIR=oh-armeabi-v7a
rm -rf "$BUILD_DIR"

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    -DCMAKE_C_COMPILER_TARGET=arm-linux-ohos -DCMAKE_CXX_COMPILER_TARGET=arm-linux-ohos \
    -DCMAKE_SYSROOT=$OHNATIVE/sysroot \
    -DCMAKE_C_FLAGS="-march=armv7-a" \
    -DCMAKE_CXX_FLAGS="-march=armv7-a" \
    -DCMAKE_CXX_STANDARD_LIBRARIES="-L/opt/ohsdk/9/native/llvm/lib/arm-linux-ohos/c++ -lhilog_ndk.z" \
    -DCROSSLIB_PATH=/opt/cross-library/linux/armeabi-v7a-oh \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
