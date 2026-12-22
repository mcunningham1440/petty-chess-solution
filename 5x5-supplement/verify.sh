#!/bin/sh
# Offline replay. Creates and removes only a temporary scratch directory.
set -eu
cd "$(dirname "$0")"
case "${1:-all}" in
    all|baby|jacobs) game=${1:-all} ;;
    *) echo "Usage: $0 [all|baby|jacobs]" >&2; exit 2 ;;
esac
test "$#" -le 1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/minichess.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
python3 src/prepare.py "$tmp/proof"
cxx=${CXX:-c++}
"$cxx" -O3 -std=c++20 src/pack.cpp -o "$tmp/pack"
"$cxx" -O3 -std=c++20 src/check.cpp -o "$tmp/check"

verify_pair() {
    name=$1
    placement=$2
    for holder in 0 1; do
        if [ "$holder" = 0 ]; then side=w; else side=b; fi
        certificate="$tmp/proof/$name-$side"
        "$tmp/pack" 5 "$placement" "$holder" unpack "$tmp/strategy" "$certificate"
        "$tmp/check" 5 "$placement" 0 "$holder" safe "$tmp/strategy"
        if [ "$name" = jacobs ] && [ "$holder" = 1 ]; then
            python3 src/check_cycle.py "$tmp/check" "$tmp/strategy"
        fi
        rm "$tmp/strategy"
    done
    echo "PASS $name draw"
}

if [ "$game" = all ] || [ "$game" = baby ]; then
    verify_pair baby kqbnr/ppppp/5/PPPPP/RNBQK
fi
if [ "$game" = all ] || [ "$game" = jacobs ]; then
    verify_pair jacobs bnrqk/ppppp/5/PPPPP/KQRNB
fi
