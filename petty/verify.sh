#!/bin/sh
set -eu
unset BOX PYTHONOPTIMIZE PYTHONPATH
exec python3 -B "$(dirname "$0")/verify.py" "$@"
