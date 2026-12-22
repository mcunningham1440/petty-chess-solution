#!/bin/sh
set -eu
cd "$(dirname "$0")"
unset BOX
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -B - <<'PY'
from pathlib import Path
import sys
sys.path.insert(0, "../verifier/scripts")
from game import play, fen
b, side = play(Path("examples/short.line").read_text())
if side != 1 or fen(b) != Path("examples/short.in").read_text().split()[1]:
    raise SystemExit("Starting line mismatch")
PY
./search "$(awk '{print $2}' examples/short.in)" 100000 8 >"$tmp/policy"
./encode examples/short.in "$tmp/tape" <"$tmp/policy"
./mailbox examples/short.in "$tmp/tape" >"$tmp/a"
./bitboard examples/short.in "$tmp" <"$tmp/tape" >"$tmp/b"
for result in a b; do
    grep '^PASS roots ' "$tmp/$result" >"$tmp/$result.line"
    sed 's/ CPU .*//' "$tmp/$result.line" >"$tmp/$result.counts"
done
diff -u "$tmp/a.counts" "$tmp/b.counts"
cat "$tmp/a.counts"
echo "PASS short example only"
