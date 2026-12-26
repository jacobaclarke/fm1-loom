#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
# Build upstream LOOM-8's simulator from this checkout's `upstream` remote, offline: detached worktrees of
# upstream/main (or $UPSTREAM_REF) and its pinned base/bsp commits, in a temporary folder.
#   tests/host/upstream_build.sh DIR   -> builds DIR/up/app/build/host/loom_host, prints its path
#   tests/host/upstream_build.sh --clean DIR   -> removes the worktrees and DIR
# Exit 2: upstream can't be built here (no `upstream` ref, or its pinned commits are not fetched).
set -euo pipefail
cd "$(dirname "$0")/../.."
ROOT=$PWD
clean() {   # (the worktrees hold only build output: delete the folder, then let each repository forget them)
    rm -rf "$1"
    for repo in "$ROOT" "$ROOT/base" "$ROOT/base/bsp"; do git -C "$repo" worktree prune; done
}
if [ "${1:-}" = --clean ]; then clean "$2"; exit 0; fi
DIR=$1
REF=${UPSTREAM_REF:-upstream/main}
skip() { echo "upstream simulator unavailable: $*" >&2; exit 2; }
git rev-parse -q --verify "$REF^{commit}" >/dev/null || skip "no $REF (git fetch upstream)"
BASE=$(git ls-tree "$REF" base | awk '{print $3}')
git -C base cat-file -e "$BASE^{commit}" 2>/dev/null || skip "base $BASE not fetched"
BSP=$(git -C base ls-tree "$BASE" bsp | awk '{print $3}')
git -C base/bsp cat-file -e "$BSP^{commit}" 2>/dev/null || skip "bsp $BSP not fetched"
mkdir -p "$DIR"
git worktree add -q --detach "$DIR/up" "$REF"
rmdir "$DIR/up/base" 2>/dev/null || true
git -C base worktree add -q --detach "$DIR/up/base" "$BASE"
rmdir "$DIR/up/base/bsp" 2>/dev/null || true
git -C base/bsp worktree add -q --detach "$DIR/up/base/bsp" "$BSP"
(cd "$DIR/up" && ./build.sh --host) >"$DIR/build.log" 2>&1 || { tail -20 "$DIR/build.log" >&2; exit 1; }
echo "$DIR/up/app/build/host/loom_host"
