#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ELF="${ELF:-$ROOT/build/pklite.elf}"
MEM="${MEM:-256}"

if [ ! -f "$ELF" ]; then
  echo "pklite: build first (scripts/build.sh)" >&2
  exit 1
fi

if [ -n "${SERIAL:-}" ]; then
  exec qemu-system-aarch64 \
    -M virt,virtualization=on \
    -cpu max \
    -display none \
    -m "$MEM" \
    -kernel "$ELF" \
    -serial "file:$SERIAL" \
    -monitor stdio \
    "$@"
fi

exec qemu-system-aarch64 \
  -M virt,virtualization=on \
  -cpu max \
  -nographic \
  -m "$MEM" \
  -kernel "$ELF" \
  "$@"
