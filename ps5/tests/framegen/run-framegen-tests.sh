#!/usr/bin/env bash
# PSGopher - frame generation (Crux2's PS5ComputeFX::OpticalFlowFG, ps5/framegen), run on the PC.
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
#
#   ps5/tests/framegen/run-framegen-tests.sh <work folder, outside the repository>
#
#  1. The SPIR-V the title carries (ps5/framegen/ps5_compute_fx_spirv.inc) is what its sources make.
#  2. ps5_compute_fx.cpp compiles as the title builds it (volk's pointers: PS5_COMPUTE_FX_VOLK).
#  3. glue_test.cpp: PSGopher's wiring (psgopher_framegen.hpp) through parallel-rdp's Granite on
#     lavapipe, as render_frame drives it (a game at 30 a second, at 1280x480 and the console's
#     5120x1920 at 8x): pictures made, a moving square found halfway.
#  4. Crux2's computefx_test.cpp (frame generation on scenes whose every moment can be drawn, the
#     scene change detection, NIS) is built with the sanitizers and run on Mesa's lavapipe; the
#     pictures it makes are left in <work folder>/out.
# Without the tools or lavapipe it says what is missing and checks nothing.
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../../.." && pwd)
work=${1:?usage: run-framegen-tests.sh <work folder>}
case $(cd "$(dirname "$work")" 2>/dev/null && pwd)/ in "$root"/*) echo "run-framegen-tests.sh: the work folder must be outside the repository" >&2; exit 2 ;; esac
mkdir -p "$work/out"
icd=${PSGOPHER_LAVAPIPE_ICD:-/opt/lavapipe/lvp_icd.json}
[[ -f $icd ]] || icd=/usr/share/vulkan/icd.d/lvp_icd.json
for tool in glslangValidator spirv-val spirv-opt python3 c++; do
    command -v "$tool" > /dev/null || { echo "framegen: NOT RUN (needs $tool)"; exit 0; }
done
[[ -f $icd ]] || { echo "framegen: NOT RUN (needs Mesa's lavapipe)"; exit 0; }
fg="$root/ps5/framegen"
rdp="$root/vendor/gopher64/parallel-rdp/parallel-rdp-standalone"

bash "$fg/make-compute-fx.sh" --check --out "$work/spirv"
if [[ -f $rdp/volk/volk.h ]]; then
    c++ -std=c++20 -fsyntax-only -Wall -Wextra -Wno-missing-field-initializers -DPS5_COMPUTE_FX_VOLK \
        -I"$rdp/volk" -I"$rdp/vulkan-headers/include" "$fg/ps5_compute_fx.cpp"
    echo "framegen: ps5_compute_fx.cpp compiles with volk (as the title builds it)"
fi
c++ -std=c++20 -fno-exceptions -O2 -g -Wall -Wextra -Wno-missing-field-initializers -fsanitize=address,undefined \
    -I"$rdp/vulkan-headers/include" "$here/computefx_test.cpp" "$fg/ps5_compute_fx.cpp" -o "$work/computefx_test" -l:libvulkan.so.1
VK_ICD_FILENAMES=$icd VK_DRIVER_FILES=$icd ASAN_OPTIONS=detect_leaks=0 "$work/computefx_test" "$work/out"

# PSGopher's wiring through Granite (the sources gopher64's build.rs builds)
if [[ -f $rdp/volk/volk.c ]]; then
    granite=$(grep -o '"parallel-rdp/parallel-rdp-standalone/\(vulkan\|util\)/[^"]*\.cpp"' "$root/vendor/gopher64/build.rs" | tr -d '"' |
        sed "s|^|$root/vendor/gopher64/|")
    cc -O1 -c -I"$rdp/vulkan-headers/include" "$rdp/volk/volk.c" -o "$work/volk.o"
    # shellcheck disable=SC2086
    mh="$fg/third_party/mihawkgen"
    for f in fg_common fg_neural fg_splat fg_vulkan; do
        c++ -std=c++20 -O1 -g -w -fsanitize=address,undefined -include volk.h -I"$rdp/volk" -I"$rdp/vulkan-headers/include" \
            -I"$mh/include" -I"$mh/src" -c "$mh/src/$f.cpp" -o "$work/mh_$f.o"
    done
    c++ -std=c++20 -O1 -c -DMIHAWKGEN_MODEL_PATH="\"$mh/model/network.fgw\"" "$fg/psgopher_mihawkgen_model.cpp" -o "$work/mh_model.o"
    # shellcheck disable=SC2086
    c++ -std=c++20 -O1 -g -w -fsanitize=address,undefined -DPS5_COMPUTE_FX_VOLK -I"$rdp/vulkan" -I"$rdp/util" -I"$rdp/volk" \
        -I"$rdp/vulkan-headers/include" -I"$fg" -I"$mh/include" "$here/glue_test.cpp" "$fg/ps5_compute_fx.cpp" $granite "$work/volk.o" \
        "$work"/mh_*.o -o "$work/glue_test" -ldl -lpthread
    for method in mihawkgen flow; do
        for size in "1280 480" "5120 1920"; do
            # shellcheck disable=SC2086
            PSGOPHER_FRAMEGEN_METHOD=$method VK_ICD_FILENAMES=$icd VK_DRIVER_FILES=$icd ASAN_OPTIONS=detect_leaks=0 \
                "$work/glue_test" $size | grep -v '^\['
        done
    done
fi
