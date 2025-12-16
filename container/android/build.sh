#!/bin/bash

if [[ $# != 1 ]];
then
    echo "e.g.: $0 [Release|Debug|Profile|ASAN]"
    exit 1
fi

export ANDROID_NDK_HOME=/opt/android-ndk

SELF_DIR="$( cd "$( dirname "$0"   )" && pwd   )"
cd ~ || exit 1
SDK_PATH=${PROJECT_NAME}-android
rm -rf "$SDK_PATH"
GIT_VERSION=$(git describe --tags --always --long --dirty=-dev)

if [[ $1 == 'Release' ]];
then
    export LDFLAGS+="-flto"
fi

echo -e "\nxxxbuild android-armeabi-v7a"
"$SELF_DIR"/arm32v7a.sh "${PWD}/$SDK_PATH/armeabi-v7a" "$1" || exit 1
echo -e "\nxxxbuild android-armeabi-v7a-19"
"$SELF_DIR"/arm32v7a-19.sh "${PWD}/$SDK_PATH/armeabi-v7a-19" "$1" || exit 1
echo -e "\nxxxbuild android-arm64-v8a"
"$SELF_DIR"/arm64v8a.sh "${PWD}/$SDK_PATH/arm64-v8a" "$1" || exit 1

cp ./"$PROJECT_NAME"/*.h "$SDK_PATH/"

if [ -d ./data ]; then
cp -R ./data "$SDK_PATH/"
fi

if [ -d ./doc ]; then
cp -R ./doc "$SDK_PATH/"
fi

if [ -f ./demo/demo.cpp ]; then
mkdir -p "$SDK_PATH/demo"
cp ./demo/demo.cpp "$SDK_PATH/demo/"
fi

echo "$GIT_VERSION" > "$SDK_PATH/VERSION"

tar -czf "${PROJECT_NAME}-android-$1-${GIT_VERSION}.tar.gz" "$SDK_PATH"
rm -rf "$SDK_PATH"

echo -e "\n\n\nversion: $GIT_VERSION"
