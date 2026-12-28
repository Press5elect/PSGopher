#!/usr/bin/env bash
# PSGopher - RADV as PSGopher links it: PS5_Vulkan's Mesa pin with Crux2's patches (../Crux2/ps5/patches/mesa-27),
# then PSGopher's (ps5/patches/mesa), built by Crux2's build-radv-crux2.sh into
# ../PS5_Vulkan/.deps/native/radv-crux2. Again after either set changes (check-sources.sh says when).
#
#   ps5/tools/build-radv.sh
#
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
crux2=$(cd -- "${CRUX2_DIR:-$root/../Crux2}" && pwd)
series=$(mktemp -d)
trap 'rm -rf "$series"' EXIT
cp "$crux2"/ps5/patches/mesa-27/*.patch "$root"/ps5/patches/mesa/*.patch "$series/"
CRUX2_MESA_PATCHES="$series" MESON=${MESON:-$root/ps5/tools/meson-radv.sh} bash "$crux2/ps5/tools/build-radv-crux2.sh"
