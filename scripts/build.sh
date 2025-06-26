#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CROSS="${CROSS:-aarch64-linux-gnu-}"

if ! command -v "${CROSS}gcc" >/dev/null 2>&1; then
  echo "pklite: missing required tool: ${CROSS}gcc" >&2
  exit 1
fi

make -C "$ROOT" CROSS="$CROSS"
echo "$ROOT/build/pklite.elf"
