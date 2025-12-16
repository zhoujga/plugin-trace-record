#!/bin/bash

mkdir -p "$1" || exit 1
BUILD_DIR=android-arm32-19
rm -rf "$BUILD_DIR"

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_ANDROID_NDK="$ANDROID_NDK_HOME" \
    -DCMAKE_ANDROID_ARCH_ABI=armeabi-v7a \
    -DANDROID_NDK="$ANDROID_NDK_HOME" \
    -DANDROID_ABI=armeabi-v7a \
    -DANDROID_PLATFORM=android-19 \
    -DANDROID_STL=c++_static \
    -DCROSSLIB_PATH=/opt/cross-library/android/armeabi-v7a-19 \
    -DCMAKE_C_STANDARD_LIBRARIES="-llog" \
    -DCMAKE_CXX_STANDARD_LIBRARIES="-llog -lc++abi -lunwind -latomic" \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
