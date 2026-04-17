#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

MODEL_REPO="${EGYPTIAN_WHISPER_REPO:-nabbra/whisper-medium-egyptian-arabic-ct2}"
DOWNLOAD_ROOT="${EGYPTIAN_WHISPER_DOWNLOAD_ROOT:-third_party/hf-models/faster-whisper}"

if [ ! -x .venv311/bin/python ]; then
  echo "missing .venv311; run scripts/bootstrap.sh first" >&2
  exit 1
fi

mkdir -p "$DOWNLOAD_ROOT"
.venv311/bin/pip install faster-whisper

KMP_DUPLICATE_LIB_OK=TRUE \
EGYPTIAN_WHISPER_REPO="$MODEL_REPO" \
EGYPTIAN_WHISPER_DOWNLOAD_ROOT="$DOWNLOAD_ROOT" \
.venv311/bin/python - <<'PY'
import os
from faster_whisper import WhisperModel

model_repo = os.environ["EGYPTIAN_WHISPER_REPO"]
download_root = os.environ["EGYPTIAN_WHISPER_DOWNLOAD_ROOT"]

WhisperModel(
    model_repo,
    device="cpu",
    compute_type="int8",
    download_root=download_root,
    cpu_threads=os.cpu_count() or 4,
    num_workers=1,
)
print(f"Egyptian Faster Whisper model ready: {model_repo}")
print(f"Cached under: {download_root}")
PY
