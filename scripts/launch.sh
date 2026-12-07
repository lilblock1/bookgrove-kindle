#!/bin/sh
# Manual-only launcher for BookGrove alpha.
# Does not stop Kindle services or change system/boot partitions.
set -eu
ROOT="/mnt/us/bookgrove"
BIN="$ROOT/bin/bookgrove"
LOG="$ROOT/bookgrove.log"
if [ ! -x "$BIN" ]; then
    echo "BookGrove binary not installed at $BIN" >&2
    exit 1
fi
mkdir -p "$ROOT/books"
exec "$BIN" >>"$LOG" 2>&1
