#!/bin/bash
# run.sh <ftlc> <g++> <outdir> : each test must print the same with both compilers. Deletes nothing.
F=$1 G=$2 O=$3; [ -x "$F" ] && [ -n "$G" ] && [ -d "$O" ] || { echo "usage: run.sh <ftlc> <g++> <outdir>"; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) || exit 2
pass=0 fail=0
for t in "$here"/*.cpp "$here"/*.c; do
  case $t in *.0.cpp|*.0.c|*.2.cpp|*.2.c) continue;; esac
  n=$(basename "$t"); n=${n%.*}
  flags=$(sed -n 's,^// flags=,,p' "$t")
  if [[ $t = *.reject.cpp ]]; then  # both compilers must refuse it
    if ! "$G" -std=c++20 -fsyntax-only "$t" 2>/dev/null && ! FTLC_NOCACHE=1 "$F" -std=c++20 $flags "$t" -o "$O/$n.f" 2>/dev/null; then pass=$((pass+1)); else echo "FAIL $n"; fail=$((fail+1)); fi
    continue
  fi
  std=c++20; grep -q "^// std=c++17" "$t" && std=c++17
  more=(); [ -f "${t%.*}.2.${t##*.}" ] && more=("${t%.*}.2.${t##*.}")
  cc=$G; [[ $t = *.c ]] && std=gnu11 cc=${G/g++/gcc}
  [ -f "${t%.*}.2.S" ] && more+=("${t%.*}.2.S")
  [ -f "${t%.*}.0.${t##*.}" ] && more=("${t%.*}.0.${t##*.}" "${more[@]}")
  if ! "$cc" -std=$std -w "${more[@]}" "$t" -o "$O/$n.g" 2>"$O/$n.g.err"; then echo "UNMEASURED $n (g++ failed)"; fail=$((fail+1)); continue; fi
  if FTLC_NOCACHE=1 "$F" -std=$std $flags "${more[@]}" "$t" -o "$O/$n.f" 2>"$O/$n.f.err" && [ "$("$O/$n.f")" = "$("$O/$n.g")" ]; then pass=$((pass+1))
  else echo "FAIL $n"; fail=$((fail+1)); fi
done
echo "pass=$pass fail=$fail"; [ "$fail" = 0 ] && [ "$pass" -gt 0 ]
