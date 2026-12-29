#!/bin/bash
# build_fast.sh <out> [pgo-train-command] : the release recipe (docs/build.md) from build/stage1, optionally trained
# on a real compile with the trained compiler written as {exe}. Deletes nothing.
set -e
cd "$(dirname "$0")/../.." || exit 1
top=$PWD out=$1 train=$2; [ -n "$out" ] || exit 2
memo_dir=$(mktemp -d "$top/build/rtmemo.XXXXXX"); n=0
for f in src/tools/train/*.c src/tools/train/*.cpp; do for o in -O0 -O3; do n=$((n+1)); mkdir -p "$memo_dir/$n"
  (cd "$memo_dir" && FTLC_RTMEMO_RECORD="$PWD/$n" FTLC_NOCACHE=1 "$top/build/stage1" $o "$top/$f" -o /dev/null); done; done
build/mkembed --rtmemo "$memo_dir" build/gen
memo=-DFTLC_RTMEMO_IMAGE=$(sha256sum build/gen/rtmemo.inc | cut -c1-64)
FTLC_NOCACHE=1 build/stage1 -std=c++23 -O3 $memo -Isrc -Ibuild/gen ${train:+--pgo-train="$train"} src/unity.cpp -static -o "$out"
