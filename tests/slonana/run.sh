#!/bin/bash
# run.sh <ftlc> <g++> <outdir> : each test must print the same with both compilers. Deletes nothing.
F=$1 G=$2 O=$3; [ -x "$F" ] && [ -n "$G" ] && [ -d "$O" ] || { echo "usage: run.sh <ftlc> <g++> <outdir>"; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) || exit 2
pass=0 fail=0
for t in "$here"/*.cpp; do
  n=$(basename "$t" .cpp)
  std=c++20; grep -q "^// std=c++17" "$t" && std=c++17
  if ! "$G" -std=$std -w "$t" -o "$O/$n.g" 2>"$O/$n.g.err"; then echo "UNMEASURED $n (g++ failed)"; fail=$((fail+1)); continue; fi
  if FTLC_NOCACHE=1 "$F" -std=$std "$t" -o "$O/$n.f" 2>"$O/$n.f.err" && [ "$("$O/$n.f")" = "$("$O/$n.g")" ]; then pass=$((pass+1))
  else echo "FAIL $n"; fail=$((fail+1)); fi
done
echo "pass=$pass fail=$fail"; [ "$fail" = 0 ] && [ "$pass" -gt 0 ]
