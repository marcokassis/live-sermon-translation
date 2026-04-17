#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if [ ! -x .venv311/bin/python ]; then
  echo "missing .venv311; run scripts/bootstrap.sh first" >&2
  exit 1
fi

exec env OMP_NUM_THREADS=1 KMP_DUPLICATE_LIB_OK=TRUE .venv311/bin/python runtime/server.py
