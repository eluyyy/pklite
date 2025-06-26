#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOG="${LOG:-$ROOT/out/serial.log}"
WAIT="${WAIT:-6}"

echo "pklite test"
echo "== host unit tests =="
make -C "$ROOT" -f Makefile.hosttest run

echo "== build =="
"$ROOT/scripts/build.sh" >/dev/null

echo "== qemu boot =="
mkdir -p "$(dirname "$LOG")"
( sleep "$WAIT"; echo quit ) | SERIAL="$LOG" "$ROOT/scripts/run-qemu.sh" \
  >/dev/null 2>&1 || true

echo "== log check =="
make -C "$ROOT/tools" >/dev/null
"$ROOT/tools/pklog" "$LOG"
