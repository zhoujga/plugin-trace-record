#!/bin/bash

if [[ $# != 1 && $# != 2 ]];
then
    echo "e.g.: $0 <android|linux|oh|windows|all> [Release|Debug|Profile]"
    echo "e.g.: $0 check"
    exit 1
fi

SELF_DIR="$( cd "$( dirname "$0"   )" && pwd   )"
cd "${SELF_DIR}" || exit 1
USER_ID=$(id -u)
GROUP_ID=$(id -g)
BUILD_TYPE=Release
if [[ $# == 2 ]];
then
    BUILD_TYPE=$2
fi

export PROJECT_NAME=CN.PIESAT.CROSS.PLUGIN-TRACERECORD

if [[ $1 == 'android' || $1 == 'all' ]]
then
    sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose run -e PROJECT_NAME=${PROJECT_NAME} CN.PIESAT.CROSS.PLUGIN-TRACERECORD-android_compiler "$HOME"/container/android/build.sh "$BUILD_TYPE" &
fi

if [[ $1 == 'linux' || $1 == 'all' ]]
then
    sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose run -e PROJECT_NAME=${PROJECT_NAME} CN.PIESAT.CROSS.PLUGIN-TRACERECORD-linux_compiler "$HOME"/container/linux/build.sh "$BUILD_TYPE" &
fi

if [[ $1 == 'oh' || $1 == 'all' ]]
then
    sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose run -e PROJECT_NAME=${PROJECT_NAME} CN.PIESAT.CROSS.PLUGIN-TRACERECORD-oh_compiler "$HOME"/container/oh/build.sh "$BUILD_TYPE" &
fi

if [[ $1 == 'windows' || $1 == 'all' ]]
then
    sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose run -e PROJECT_NAME=${PROJECT_NAME} CN.PIESAT.CROSS.PLUGIN-TRACERECORD-windows_compiler "$HOME"/container/windows/build.sh "$BUILD_TYPE" &
fi

if [[ $1 == 'check' || $1 == 'all' ]]
then
    sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose run -e PROJECT_NAME=${PROJECT_NAME} CN.PIESAT.CROSS.PLUGIN-TRACERECORD-linux_checker "$HOME"/container/check &
fi

wait

sudo UID="$USER_ID" GID="$GROUP_ID" HOME="$HOME" docker-compose down

if [[ $1 == 'all' ]]
then
    reset
fi
