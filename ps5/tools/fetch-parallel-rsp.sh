#!/usr/bin/env bash
# PSGopher - ParaLLEl-RSP (the RSP recompiler, with GNU Lightning in its tree) at the pinned revision
# in vendor/parallel-rsp, with ps5/patches/parallel-rsp/ps5.patch. Gopher64's core builds it into
# the RSP's Recompiler mode (BENCH > Emulation > RSP; off by default).
#
#   ps5/tools/fetch-parallel-rsp.sh            fetch (or reset) vendor/parallel-rsp and apply the patch
#   ps5/tools/fetch-parallel-rsp.sh --export   write vendor/parallel-rsp's changes back to ps5.patch
#   ps5/tools/fetch-parallel-rsp.sh --check    apply the patch to a fresh checkout at the pin
#
# ParaLLEl-RSP (github.com/Themaister/parallel-rsp, MIT or LGPL-3.0; GNU Lightning LGPL-3.0) is not
# modified on GitHub: PSGopher's changes to it are this one patch.
#
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
upstream=https://github.com/Themaister/parallel-rsp.git
# master of 2026-05-11
revision=9ab776a2ce28899769c4f911403234cac62fc799
patch="$root/ps5/patches/parallel-rsp/ps5.patch"
vendor="$root/vendor/parallel-rsp"

checkout() { # $1: directory
    local dir=$1
    if [[ ! -d $dir/.git ]]; then
        git clone -q --filter=blob:none "$upstream" "$dir"
    fi
    git -C "$dir" fetch -q origin "$revision" 2>/dev/null || git -C "$dir" fetch -q origin
    git -C "$dir" checkout -q --force "$revision"
    git -C "$dir" clean -qfdx
}

case ${1:-} in
    --export)
        [[ -d $vendor/.git ]] || { echo "no vendor/parallel-rsp: run ${0##*/} first" >&2; exit 1; }
        mkdir -p "$(dirname "$patch")"
        git -C "$vendor" add -A -N
        git -C "$vendor" diff --binary "$revision" -- . > "$patch"
        echo "==> $(git -C "$vendor" diff --stat "$revision" -- . | tail -1) -> ${patch#$root/}"
        ;;
    --check)
        tmp=$(mktemp -d)
        trap 'rm -rf "$tmp"' EXIT
        checkout "$tmp/parallel-rsp"
        if [[ -s $patch ]]; then
            git -C "$tmp/parallel-rsp" apply --check "$patch" && echo "==> parallel-rsp ps5.patch applies to $revision"
        else
            echo "==> no parallel-rsp patch"
        fi
        ;;
    "")
        mkdir -p "$root/vendor"
        checkout "$vendor"
        if [[ -s $patch ]]; then
            git -C "$vendor" apply "$patch"
        fi
        echo "==> vendor/parallel-rsp at ${revision:0:12}$([[ -s $patch ]] && echo " + ps5.patch")"
        ;;
    *) echo "usage: ${0##*/} [--export|--check]" >&2; exit 2 ;;
esac
