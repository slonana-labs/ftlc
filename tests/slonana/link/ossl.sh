#!/bin/bash
# compile OpenSSL's own compile commands with ftlc: objects to /l/obj-ossl, one line per failure
cd /l/openssl || exit 2; mkdir -p /l/obj-ossl
[ -s /l/ossl.cmds ] || make -n build_libs 2>/dev/null | grep ' -c ' > /l/ossl.cmds
grep -n . /l/ossl.cmds | xargs -d'\n' -P8 -I{} bash -c '
  l=$1; n=${l%%:*}; cmd=${l#*:}; eval "a=($cmd)"; args=(); skip=0; src=""
  for ((i=1;i<${#a[@]};i++)); do x=${a[i]}; case $x in -o) i=$((i+1));; -MMD|-MF|-MT) [ $x = -MMD ] || i=$((i+1));; -m64|-pthread|-Wa,*) ;; *.c|*.s|*.S) src=$x; args+=("$x");; *) args+=("$x");; esac; done
  timeout 300 /f/build/stage1 "${args[@]}" -o /l/obj-ossl/$n.o >/dev/null 2>/l/obj-ossl/$n.err || echo "$n $src"' _ {}
