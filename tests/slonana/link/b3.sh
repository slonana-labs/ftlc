#!/bin/bash
F=/f/build/stage1; export FTLC_NOCACHE=1
cc() { out=$1; shift; mkdir -p /l/obj-$out; for s in "$@"; do b=$(echo "${s%.*}" | tr '/.' '__'); $F -c -w "${flags[@]}" "$s" -o /l/obj-$out/$b.o 2>/l/obj-$out/$b.err || echo "FAIL $out $s: $(grep -m1 error /l/obj-$out/$b.err | cut -c1-200)"; done; }
#cd /l/x/curl/lib && flags=(-DHAVE_CONFIG_H -DBUILDING_LIBCURL -DCURL_STATICLIB -I../include -I. -I/l/openssl/include) && cc curl *.c vauth/*.c vtls/*.c vquic/*.c vssh/*.c
cd /l/x/libarchive/libarchive && flags=(-DHAVE_CONFIG_H -I.. -I. -idirafter /shim) && cc ar $(ls *.c | grep -v windows)
#cd /l/x/ngtcp2 && flags=(-DHAVE_CONFIG_H -DHAVE_ARPA_INET_H -DHAVE_NETINET_IN_H -DHAVE_ENDIAN_H -DHAVE_BE64TOH -DHAVE_UNISTD_H -I. -Ilib -Ilib/includes -Icrypto -Icrypto/includes -idirafter /shim) && cc ng lib/*.c crypto/shared.c crypto/gnutls/*.c
