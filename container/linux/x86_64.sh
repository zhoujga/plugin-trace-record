#!/bin/bash

SYSTEM_NAME=Linux
SYSTEM_PROCESSOR=x86_64

mkdir -p "$1" || exit 1
BUILD_DIR=linux-x86_64
rm -rf "$BUILD_DIR"

if [[ $2 == Release ]]; then
(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="ASAN" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1/${PROJECT_NAME}-asan.so" && \
    rm -rf $BUILD_DIR
    ) || exit 1
fi

(cmake -GNinja -B$BUILD_DIR \
    -DCMAKE_BUILD_TYPE="$2" \
    -DCMAKE_SYSTEM_NAME=$SYSTEM_NAME -DCMAKE_SYSTEM_PROCESSOR=$SYSTEM_PROCESSOR \
    "./" && \
    cmake --build $BUILD_DIR && \
    cp "$BUILD_DIR/${PROJECT_NAME}/$PROJECT_NAME.so" "$1" && \
    rm -rf $BUILD_DIR
    ) || exit 1
