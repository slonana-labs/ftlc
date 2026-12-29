#!/bin/bash
# build zlib, zstd, numa, liburing objects with ftlc
F=/f/build/stage1; export FTLC_NOCACHE=1
cc() { out=$1; shift; mkdir -p /l/obj-$out; for s in "$@"; do $F -c -w "${flags[@]}" "$s" -o /l/obj-$out/$(basename "${s%.*}").o 2>/l/obj-$out/$(basename "${s%.*}").err || echo "FAIL $out $s: $(grep -m1 error /l/obj-$out/$(basename "${s%.*}").err | cut -c1-160)"; done; }
cd /l/x/zlib && flags=(-I.) && cc z adler32.c compress.c crc32.c deflate.c gzclose.c gzlib.c gzread.c gzwrite.c infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c
cd /l/x/libzstd/lib && flags=(-I. -Icommon -DXXH_NAMESPACE=ZSTD_ -DZSTD_LEGACY_SUPPORT=0) && cc zstd common/*.c compress/*.c decompress/*.c decompress/*.S dictBuilder/*.c
cd /l/x/liburing && { [ -f config-host.h ] || ./configure --cc=gcc --cxx=g++ >/l/uring.conf 2>&1; } && flags=(-idirafter /shim -include /l/uring_shim.h -include config-host.h -D_GNU_SOURCE -D__uring_memset=memset) && cc uring src/setup.c src/queue.c src/register.c src/syscall.c src/version.c
cd /l/x/numactl && { [ -f config.h ] || { [ -x configure ] || autoreconf -i >/l/numa.conf 2>&1; ./configure >>/l/numa.conf 2>&1; }; } && flags=(-I. -idirafter /shim -D_GNU_SOURCE -Dnuma_node_to_cpus_v2=numa_node_to_cpus -Difr_ifindex=ifr_mtu -include config.h) && cc numa libnuma.c syscall.c distance.c sysfs.c rtnetlink.c /l/numa_shim.c
