#!/bin/bash
# ./build.sh [BUILD_DIR]       64-bit PC program: build/reVCS
# ARM64=1 ./build.sh           for handhelds (Debian 13, glibc 2.38 or newer), with the cross compiler in a container (docker): build-arm64/reVCS
# JOBS: number of parallel jobs, default 4. Nothing is installed or started.
cd "$(dirname "$0")" || exit 1
if [ -n "$ARM64" ] && [ -z "$IN_CONTAINER" ]; then
	docker build -t revcs-aarch64 vendor/aarch64 || exit 1
	exec docker run --rm -u "$(id -u):$(id -g)" -e ARM64=1 -e IN_CONTAINER=1 -e JOBS="${JOBS:-4}" -v "$PWD:$PWD" -w "$PWD" revcs-aarch64 ./build.sh "${1:-build-arm64}"
fi
B=${1:-build}; F=linux64; [ -n "$ARM64" ] && F=linuxarm64
cmake -G Ninja -S . -B "$B" -DCMAKE_TOOLCHAIN_FILE="$PWD/vendor/$F.cmake" && cmake --build "$B" -j "${JOBS:-4}" --target reVCS && echo "$B/reVCS"
