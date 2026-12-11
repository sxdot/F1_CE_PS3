#!/bin/bash
# android/build-runtime.sh: compiles the runtime and SPU code for Android arm64 (F1CE_RUNTIME_ONLY; SDL3 host with Vulkan + OpenGL) in the
# gt4r-linux podman image with the host's Android NDK mounted read-only. 4 jobs, ccache, idle priority.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
ndk=${ANDROID_NDK:-$(ls -d "$HOME"/Android/Sdk/ndk/* | sort -V | tail -1)}
pod=$HOME/Projects/GT-Mod-Manager/build/desktop-preview/podman.JzGYRh3b
cache=$HOME/Projects/GT-Mod-Manager/build/cache
export CONTAINERS_CONF=$pod/containers.conf
mkdir -p "$HOME/.cache/ccache"
podman --root "$pod/storage" --runroot "$pod/run" --storage-driver vfs run --rm --cpus 4 \
  --volume "$src:$src" --volume "$ndk:/ndk:ro" --volume "$cache:/workspace" --volume "$HOME/.cache/ccache:/ccache" \
  --workdir "$src" localhost/gt4r-linux:24.04 bash -ec '
. /workspace/ccache-setup.sh
export CCACHE_BASEDIR=/home/dylan
cmake -S . -B build-android-arm64 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=/ndk/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
  -DF1CE_HOST='"${F1CE_HOST:-SDL}"' -DF1CE_VULKAN=ON -DF1CE_RUNTIME_ONLY=ON '"${CMAKE_EXTRA:-}"'
nice -n 19 chrt -i 0 cmake --build build-android-arm64 -j4 -- -k 0 '"${TARGETS:-}"'
'
