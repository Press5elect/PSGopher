#!/usr/bin/env bash
# PSGopher (from PS5 Vulkan Template, MIT) - the payload SDK this title builds with, at a pinned revision.
#
#   ps5/tools/setup-sdk.sh       install it into .deps/native/ps5-payload-sdk (once a revision)
#
# The SDK is my fork, ../PS5_PayloadSDK: the upstream release with the PS5
# platform layer (libps5platform.a, include/ps5platform) installed over it. The
# pinned revision is exported with git archive, so a build never depends on the
# fork's working tree, and the SDK directory records it, as PS5 RetroArch and
# PS5 vkQuake pin theirs. RADV's archive, its link recipe and the packaging
# tools stay PS5_Vulkan's.
#
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
cache="$root/.deps/native"
sdk="$cache/ps5-payload-sdk"
sdk_fork="${PS5_PAYLOAD_SDK_FORK:-$root/../PS5_PayloadSDK}"
# 611893f: /data through the Lapy daemon (ps5platform/elevation.h), an opt-in no sample calls.
# Never older than 6b63a2a, the platform layer's localeconv in the C locale (ps5_localeconv).
sdk_revision=88d6e41ec7ee7e76d871ff14cd78b5cc4c8e5989  # PS5_PayloadSDK main, 2026-11-24 (over v0.45); Crux2 v1.0.24 runs 3345cde

# The start-up code of the two helpers (ps5/elevation, ps5/broker) is made from the source with this
# patch (firmware 14.00 to 14.42, from Cemu-PS5): the installer keeps the release's ready-made one, which
# ends a payload before main() on a firmware newer than 14.10. (The title has its own start-up code.)
crt_patch="$root/ps5/patches/payload-sdk/crt-firmware-14.patch"
crt_stamp="$sdk_revision $(sha256sum < "$crt_patch" | cut -c1-16)"

if [[ ! -f $sdk/.ps5-sdk-revision || $(<"$sdk/.ps5-sdk-revision") != "$sdk_revision" ||
      ! -f $sdk/.psgopher-crt || $(<"$sdk/.psgopher-crt") != "$crt_stamp" ]]; then
    git -C "$sdk_fork" cat-file -e "$sdk_revision^{commit}" 2>/dev/null || {
        echo "the payload SDK fork at $sdk_fork does not have $sdk_revision" >&2
        exit 2
    }
    mkdir -p "$cache"
    sdk_tree=$(mktemp -d)
    git -C "$sdk_fork" archive "$sdk_revision" | tar -x -C "$sdk_tree"
    bash "$sdk_tree/platform/tools/setup-sdk.sh" "$sdk" "$sdk_revision" "$cache" >&2
    patch -s -p1 -d "$sdk_tree" < "$crt_patch"
    crt_clang=$(readlink -f "${PS5_CLANG:-$(command -v clang)}")
    : > "$sdk_tree/Makefile.inc" # (it only looks for LLVM, which is named here)
    make -s -C "$sdk_tree/crt" crt1.o CC="$crt_clang" LD="$(dirname "$crt_clang")/ld.lld" >&2
    install -m 0644 "$sdk_tree/crt/crt1.o" "$sdk/target/lib/crt1.o"
    printf '%s' "$crt_stamp" > "$sdk/.psgopher-crt"
    rm -rf -- "$sdk_tree"
fi
[[ -x $sdk/bin/prospero-lld && -d $sdk/target/include ]] || { echo "the pinned PS5 payload SDK is incomplete" >&2; exit 2; }
echo "$sdk"
