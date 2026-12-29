#!/bin/bash
# link.sh : link every object into one program; memory capped so it cannot take the desktop down.
ulimit -v 28000000
cd /w/obj && timeout 900 /f/build/stage1 -std=c++20 -ferror-limit=0 -idirafter /shim $(ls *.o) -o /w/slonana.ftlc > /w/link.log 2>&1
echo "exit $?"
