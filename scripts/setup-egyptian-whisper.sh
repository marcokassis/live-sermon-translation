#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

MODEL_REPO="${EGYPTIAN_WHISPER_REPO:-nabbra/whisper-medium-egyptian-arabic-ct2}"
FALLBACK_MODEL="${EGYPTIAN_WHISPER_FALLBACK_MODEL:-large-v3-turbo}"
DOWNLOAD_ROOT="${EGYPTIAN_WHISPER_DOWNLOAD_ROOT:-third_party/hf-models/faster-whisper}"

if [ ! -x .venv311/bin/python ]; then
  echo "missing .venv311; run scripts/bootstrap.sh first" >&2
  exit 1
fi

mkdir -p "$DOWNLOAD_ROOT"
.venv311/bin/pip install faster-whisper

KMP_DUPLICATE_LIB_OK=TRUE \
EGYPTIAN_WHISPER_REPO="$MODEL_REPO" \
EGYPTIAN_WHISPER_FALLBACK_MODEL="$FALLBACK_MODEL" \
EGYPTIAN_WHISPER_DOWNLOAD_ROOT="$DOWNLOAD_ROOT" \
.venv311/bin/python - <<'PY'
import os
from faster_whisper.utils import download_model

model_repo = os.environ["EGYPTIAN_WHISPER_REPO"]
fallback_model = os.environ["EGYPTIAN_WHISPER_FALLBACK_MODEL"]
download_root = os.environ["EGYPTIAN_WHISPER_DOWNLOAD_ROOT"]

for model_name in [model_repo, fallback_model]:
    if not model_name:
        continue
    download_model(
        model_name,
        cache_dir=download_root,
    )
    print(f"Faster Whisper model cached: {model_name}")
print(f"Cached under: {download_root}")
PY
