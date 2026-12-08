#!/bin/sh
# Manual-only diagnostic launcher for BookGrove alpha.
# Does not stop Kindle services or change system/boot partitions.
ROOT="/mnt/us/bookgrove"
BIN="$ROOT/bin/bookgrove"
LOG="$ROOT/bookgrove.log"

# Create the log before launching the app so startup failures are captured.
if ! mkdir -p "$ROOT/books"; then
    echo "BookGrove: cannot create $ROOT/books" >&2
    exit 1
fi
if ! : >>"$LOG"; then
    echo "BookGrove: cannot write log at $LOG" >&2
    exit 1
fi
exec >>"$LOG" 2>&1

echo "=== BookGrove diagnostic start ==="
date
echo "Device ID:"
cat /proc/usid 2>&1
echo "Kernel:"
uname -a 2>&1
echo "Architecture:"
uname -m 2>&1
echo "Executable:"
ls -l "$BIN" 2>&1

if [ ! -x "$BIN" ]; then
    echo "ERROR: BookGrove binary missing or not executable: $BIN"
    echo "=== Diagnostic end (launcher error) ==="
    exit 1
fi

echo "Starting BookGrove..."
"$BIN"
RC=$?
echo "BookGrove exit code: $RC"
echo "=== Diagnostic end ==="
exit "$RC"
