#!/bin/bash
# link.sh : link every object into one program; memory capped so it cannot take the desktop down.
ulimit -v 40000000
cd /w/obj && /usr/bin/time -f "peakKB %M wall %es user %Us sys %Ss cpu %P majfl %F" timeout 900 /f/build/stage1 --time /l/obj-gost/gost28147.o -std=c++20 -ferror-limit=0 -idirafter /shim $(ls *.o) /l/obj-ossl/*.o /l/obj-z/*.o /l/obj-zstd/*.o /l/obj-uring/*.o /l/obj-numa/*.o /l/obj-boost/*.o /l/obj-ch/*.o /l/obj-curl/*.o /l/obj-ar/*.o /l/obj-ng/*.o /l/obj-gmp/*.o /l/obj-nettle/*.o /l/obj-tls2/*.o /l/obj-shim/*.o -o /w/slonana.ftlc > /w/link.log 2>&1
echo "exit $?"
