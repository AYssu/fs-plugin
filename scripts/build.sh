#!/usr/bin/env bash
set -euo pipefail
plugin_root="$(cd -- "$(dirname -- "$0")/.." && pwd)"
plugin_ndk="${ANDROID_NDK_HOME:-/home/sking/Android/Sdk/ndk/28.2.13676358}"
plugin_compiler="$plugin_ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android23-clang++"
mkdir -p "$plugin_root/dist/arm64-v8a"
variants=(standard safe fast)
for i in 0 1 2; do
 "$plugin_compiler" -shared -fPIC -O2 -std=c++17 -fvisibility=hidden -fno-exceptions -fno-rtti -static-libstdc++ \
  -DSGG_KERNEL_VARIANT="$i" -ffunction-sections -fdata-sections -Wl,--gc-sections,--strip-all,-z,max-page-size=16384,-z,relro,-z,now \
  "$plugin_root/kernel/src/kernel_reader.cpp" -o "$plugin_root/dist/arm64-v8a/libfscan_${variants[$i]}.so"
done
python3 "$plugin_root/scripts/make_catalog.py"
