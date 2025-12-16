#!/bin/bash

if [[ $# != 0 && $# != 1 ]];
then
    echo "e.g.: $0 [Release|Debug|Profile|ASAN]"
    exit 1
fi

DEMO_DIR="$( cd "$( dirname "$0"   )" && pwd   )" && cd "$DEMO_DIR" || exit 1

BUILD_DIR="make_build"
rm -rf "$BUILD_DIR" && mkdir "$BUILD_DIR" && cd "$BUILD_DIR" || exit 1

if [[ $# == 1 ]];
then
    (cmake -GNinja -DCMAKE_BUILD_TYPE="$1" ../.. && ninja) || exit 1
else
    (cmake -GNinja ../.. && ninja) || exit 1
fi

