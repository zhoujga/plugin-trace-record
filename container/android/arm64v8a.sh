#!/bin/bash

mkdir -p "$1" || exit 1
BUILD_DIR=android-arm64
rm -rf "$BUILD_DIR"

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_ANDROID_NDK="$ANDROID_NDK_HOME" \
    -DCMAKE_ANDROID_ARCH_ABI=arm64-v8a \
    -DANDROID_NDK="$ANDROID_NDK_HOME" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-21 \
    -DANDROID_STL=c++_static \
    -DCROSSLIB_PATH=/opt/cross-library/android/arm64-v8a \
    -DCMAKE_C_STANDARD_LIBRARIES="-llog" \
    -DCMAKE_CXX_STANDARD_LIBRARIES="-llog -lc++abi -lunwind -latomic" \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
