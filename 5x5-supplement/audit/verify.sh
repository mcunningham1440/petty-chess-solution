#!/bin/sh
# Use a clean Fairy-Stockfish src directory. Build outside the checkout.
set -eu
if [ "$#" -ne 1 ] || [ ! -f "$1/Makefile" ] || [ ! -f "$1/variant.cpp" ]; then
    echo "Usage: $0 /path/to/Fairy-Stockfish/src" >&2
    exit 2
fi
engine=$(cd "$1" && pwd)
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/minichess-audit.XXXXXX")
tmp=$(cd "$tmp" && pwd)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
python3 src/prepare.py "$tmp/proof"
mkdir "$tmp/src"
cp -R "$engine/." "$tmp/src/"
cp audit/main.cpp "$tmp/src/main.cpp"
make -C "$tmp/src" -j"${JOBS:-4}" all ARCH="${ARCH:-apple-silicon}" COMP="${COMP:-clang}"
"${CXX:-c++}" -O3 -std=c++20 src/pack.cpp -o "$tmp/pack"
for name in baby jacobs; do
    case "$name" in
        baby) placement=kqbnr/ppppp/5/PPPPP/RNBQK ;;
        jacobs) placement=bnrqk/ppppp/5/PPPPP/KQRNB ;;
    esac
    for holder in 0 1; do
        if [ "$holder" = 0 ]; then side=w; else side=b; fi
        "$tmp/pack" 5 "$placement" "$holder" unpack "$tmp/strategy" "$tmp/proof/$name-$side"
        (cd audit && "$tmp/src/stockfish" "$name" "$holder" "$tmp/strategy") >"$tmp/log"
        cat "$tmp/log"
        sed -n '/^PASS /s/ cpu .*//p' "$tmp/log" >>"$tmp/counts"
        rm "$tmp/strategy"
    done
done
diff -u audit/expected.txt "$tmp/counts"
echo 'PASS all four Fairy-Stockfish cross-checks'
