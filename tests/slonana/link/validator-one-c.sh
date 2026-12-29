#!/bin/bash
# one-c.sh <line-number> : ftlc -c one entry of /w/list.tsv into /w/obj
IFS=$'\t' read -r f o < <(sed -n "$1p" /w/list.tsv)
eval "a=($o)"
timeout 300 /f/build/stage1 -c -idirafter /shim "${a[@]}" $(sort -u /w/defs/$1 2>/dev/null) "$f" -o /w/obj/$1.o >/dev/null 2>/w/obj/$1.err || echo "$f"
