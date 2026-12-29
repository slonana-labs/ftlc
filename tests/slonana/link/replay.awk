# make log -> one ftlc -c command per library source, keeping its -I/-D/-include flags
/Entering directory/ { match($0, /'[^']*'/); st[++n] = substr($0, RSTART + 1, RLENGTH - 2); next }
/Leaving directory/ { n--; next }
/^libtool: link|^libtool: install/ { next }
/(^libtool: compile: +gcc |^gcc ).* -c / {
    dir = n ? st[n] : root
    if (dir !~ keep) next
    src = ""; fl = ""
    for (i = 1; i <= NF; i++) {
        if ($i ~ /^-[ID]/) fl = fl " " $i
        else if ($i == "-include") { fl = fl " -include " $(++i) }
        else if ($i ~ /\.c$/ && $i !~ /^-/) src = $i
    }
    if (src == "") next
    key = dir "/" src
    if (seen[key]++) next
    gsub(/\/l\/x\/|[\/.]/, "_", key)
    printf "cd %s && $F -c -w -idirafter /l/stubs -D_GMP_H_HAVE_FILE=1 -Dsecure_getenv=getenv -D_GMP_H_HAVE_OBSTACK=1%s %s -o /l/obj-%s/%s.o 2>/l/obj-%s/%s.err || echo \"FAIL %s/%s: $(grep -m1 error /l/obj-%s/%s.err | cut -c1-170)\"\n", dir, fl, src, lib, key, lib, key, dir, src, lib, key
}
