#!/bin/bash
# boost.context asm and clickhouse-cpp (with its lz4 and cityhash)
F=/f/build/stage1; export FTLC_NOCACHE=1
cc() { out=$1; shift; mkdir -p /l/obj-$out; for s in "$@"; do b=$(basename "$(dirname "$s")")_$(basename "${s%.*}"); b=${b#._}; $F -c -w "${flags[@]}" "$s" -o /l/obj-$out/$b.o 2>/l/obj-$out/$b.err || echo "FAIL $out $s: $(grep -m1 error /l/obj-$out/$b.err | cut -c1-200)"; done; }
cd /l/x/boost/libs/context/src/asm && flags=() && cc boost *.S
cd /l/x/clickhouse-cpp && { [ -f contrib/lz4/lz4/lz4.c ] && lz=contrib/lz4/lz4 || lz=contrib/lz4; flags=(-std=c++17 -I$HOME/.local/include -Icontrib -Icontrib/absl -Icontrib/cityhash/cityhash -include typeinfo -idirafter /shim); H=$HOME/.local/include/clickhouse; cc ch $H/*.cpp $H/base/*.cpp $H/columns/*.cpp $H/types/*.cpp contrib/cityhash/cityhash/*.cc contrib/absl/absl/numeric/*.cc; flags=(-idirafter /shim); cc ch $lz/*.c contrib/zstd/*.c; }
