# Usage: sh tests/plugins/run.sh <ftlc-plugins> <outdir>. outdir must exist.
# name.cpp must build and print name.expected; name.reject.cpp must fail with the text after "// error: ".
# name.dies.cpp must build, then stop with exit 1 and the message in name.dies.expected.
ftlc=$1 out=$2
[ -x "$ftlc" ] && [ -d "$out" ] || { echo "usage: sh tests/plugins/run.sh <ftlc-plugins> <outdir>" >&2; exit 2; }
cd "$(dirname "$0")" || exit 2
pass=0 fail=0
for f in *.cpp ../../examples/languages/*/*.cpp; do
    n=${f%.cpp}
    case $f in
    *.reject.cpp)
        want=$(sed -n 's|^// error: ||p' "$f")
        if FTLC_NOCACHE=1 "$ftlc" "$f" -o "$out/${n##*/}" > "$out/${n##*/}.log" 2>&1; then r="built"; else
            if grep -qF -- "$want" "$out/${n##*/}.log"; then r=; else r="wrong error"; fi
        fi ;;
    *.dies.cpp)
        r=
        if ! FTLC_NOCACHE=1 "$ftlc" "$f" -o "$out/${n##*/}" > "$out/${n##*/}.log" 2>&1; then r="build failed"; else
            "$out/${n##*/}" > "$out/${n##*/}.out" 2>&1; [ $? = 1 ] && grep -qF -f "$n.expected" "$out/${n##*/}.out" || r="did not stop as expected"
        fi ;;
    *)
        r=
        if ! FTLC_NOCACHE=1 "$ftlc" "$f" -o "$out/${n##*/}" > "$out/${n##*/}.log" 2>&1; then r="build failed"
        elif ! "$out/${n##*/}" > "$out/${n##*/}.out" || ! cmp -s "$out/${n##*/}.out" "$n.expected"; then r="wrong output"
        fi ;;
    esac
    if [ -z "$r" ]; then pass=$((pass + 1)); else fail=$((fail + 1)); echo "FAIL $n: $r ($out/$n.log)"; fi
done
echo "pass $pass fail $fail"
[ "$fail" = 0 ] && [ "$pass" -gt 0 ]
