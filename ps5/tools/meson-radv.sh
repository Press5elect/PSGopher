#!/usr/bin/env bash
# PSGopher - meson for the RADV build (docs/dev/building.md): Crux2's Mesa 27 patch replaced the option
# amd-use-llvm with amd-options, whose old name takes no "false" any more, and PS5_Vulkan's
# tools/build-radv.sh still passes it. Passed on under its new name: an empty list, no LLVM, as before.
#
#   MESON=$PWD/ps5/tools/meson-radv.sh ../Crux2/ps5/tools/build-radv-crux2.sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
args=()
for a in "$@"; do [[ $a == -Damd-use-llvm=false ]] && a=-Damd-options=; args+=("$a"); done
exec meson "${args[@]}"
