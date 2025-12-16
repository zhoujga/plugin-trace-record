#!/bin/bash

SYSTEM_NAME=Windows
SYSTEM_PROCESSOR=x86_64
SYSTEM_VERSION=7.0
SYSROOT=/usr/lib/gcc/x86_64-w64-mingw32/10-posix
export AR=x86_64-w64-mingw32-gcc-ar
export CC=x86_64-w64-mingw32-gcc
export AS=$CC
export CXX=x86_64-w64-mingw32-g++
export RC=x86_64-w64-mingw32-windres
export LD=x86_64-w64-mingw32-ld
export RANLIB=x86_64-w64-mingw32-ranlib
export STRIP=x86_64-w64-mingw32-strip

mkdir -p "$1" || exit 1
BUILD_DIR=windows-x86_64
rm -rf "$BUILD_DIR"

#为同时支持win7、win10、win11使用msvcr120.dll/msvcr120d.dll代替msvcrt.dll/msvcrtd.dll
#需要安装visual-c-2013-redistributable-package:
#https://support.microsoft.com/en-us/topic/update-for-visual-c-2013-redistributable-package-d8ccd6a5-4e26-c290-517b-8da6cfdf4f10
SELF_DIR="$( cd "$( dirname "$0"   )" && pwd   )"
x86_64-w64-mingw32-gcc -dumpspecs > "$SELF_DIR/c_compile.specs"
sed -i 's/lmsvcrtd/lmsvcr120d/g' "$SELF_DIR/c_compile.specs"
sed -i 's/lmsvcrt/lmsvcr120/g' "$SELF_DIR/c_compile.specs"
x86_64-w64-mingw32-g++ -dumpspecs > "$SELF_DIR/cxx_compile.specs"
sed -i 's/lmsvcrtd/lmsvcr120d/g' "$SELF_DIR/cxx_compile.specs"
sed -i 's/lmsvcrt/lmsvcr120/g' "$SELF_DIR/cxx_compile.specs"
export CPPFLAGS=" -DCURL_STATICLIB -DZMQ_STATIC -DCZMQ_STATIC -DLIBXML_STATIC -DCPL_DISABLE_DLL -DASN1_STATIC -DCAIRO_WIN32_STATIC_BUILD -DXML_STATIC -DLZ4_STATIC_LINKING_ONLY -DLZ4_PUBLISH_STATIC_FUNCTIONS -DPCRE_STATIC -DWINVER=0x0601 -D_WIN32_WINNT=0x0601 -D_WIN32_WINDOWS=0x0601 -DWINAPI_FAMILY=0x3 -DIOWIN32_USING_WINRT_API=0 -DSQLITE_OS_WINRT=0 -DSQLITE_OS_WINCE=0 -DSQLITE_OS_WIN=1 -DSQLITE_OS_WINNT=1"
export CFLAGS="-specs=$SELF_DIR/c_compile.specs -O2 -fstack-protector $CPPFLAGS"
export CXXFLAGS="-specs=$SELF_DIR/cxx_compile.specs -O2 -fstack-protector $CPPFLAGS"
export LDFLAGS=" -s -L/usr/x86_64-w64-mingw32/lib -L/usr/lib/gcc/x86_64-w64-mingw32/10-posix"

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_TOOLCHAIN_FILE="${SELF_DIR}/mingw-w64-x86_64.cmake" \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR -DCMAKE_SYSTEM_VERSION=$SYSTEM_VERSION -DCMAKE_SYSROOT=$SYSROOT \
    -DCMAKE_C_FLAGS="$CFLAGS" \
    -DCMAKE_CXX_FLAGS="$CXXFLAGS" \
    -DCMAKE_C_STANDARD_LIBRARIES="$LDFLAGS -L/opt/cross-library/windows/x86_64/lib -lgetpid -liphlpapi -ldl" \
    -DCMAKE_CXX_STANDARD_LIBRARIES="$LDFLAGS -L/opt/cross-library/windows/x86_64/lib -lgetpid -liphlpapi -ldl" \
    -DCROSSLIB_PATH=/opt/cross-library/windows/x86_64 \
    "./" && \
    cmake --build $BUILD_DIR && \
    cd "${BUILD_DIR}/${PROJECT_NAME}" && \
    gendef "${PROJECT_NAME}.dll" && \
    x86_64-w64-mingw32-dlltool -d "${PROJECT_NAME}.def" -D "${PROJECT_NAME}.dll" -l "${PROJECT_NAME}.lib" && \
    cd ../.. && \
    cp "${BUILD_DIR}/${PROJECT_NAME}/${PROJECT_NAME}.dll" "$1" && \
    cp "${BUILD_DIR}/${PROJECT_NAME}/${PROJECT_NAME}.lib" "$1" && \
    rm -rf $BUILD_DIR && \
    rm "$SELF_DIR/c_compile.specs" && \
    rm "$SELF_DIR/cxx_compile.specs"
    ) || exit 1

