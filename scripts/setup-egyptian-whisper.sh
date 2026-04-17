#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

MODEL_REPO="${EGYPTIAN_WHISPER_REPO:-nabbra/whisper-medium-egyptian-arabic}"
MODEL_DIR="third_party/hf-models/whisper-medium-egyptian-arabic"
OPENAI_WHISPER_DIR="third_party/openai-whisper"
OUTPUT_MODEL="third_party/whisper.cpp/models/ggml-medium-egy.bin"

if [ ! -d third_party/whisper.cpp ]; then
  echo "third_party/whisper.cpp is missing. Run scripts/bootstrap.sh first." >&2
  exit 1
fi

if ! command -v git >/dev/null 2>&1; then
  echo "git is required" >&2
  exit 1
fi

if [ ! -x .venv311/bin/python ]; then
  echo "missing .venv311; run scripts/bootstrap.sh first" >&2
  exit 1
fi

if ! command -v git-lfs >/dev/null 2>&1; then
  echo "git-lfs is required to download Hugging Face model weights." >&2
  echo "Install it, then run: git lfs install" >&2
  exit 1
fi

mkdir -p third_party/hf-models

if [ ! -d "$MODEL_DIR" ]; then
  git clone "https://huggingface.co/${MODEL_REPO}" "$MODEL_DIR"
else
  git -C "$MODEL_DIR" pull --ff-only
fi

if [ ! -d "$OPENAI_WHISPER_DIR" ]; then
  git clone https://github.com/openai/whisper "$OPENAI_WHISPER_DIR"
else
  git -C "$OPENAI_WHISPER_DIR" pull --ff-only
fi

.venv311/bin/pip install transformers safetensors

python3 third_party/whisper.cpp/models/convert-h5-to-ggml.py "$MODEL_DIR" "$OPENAI_WHISPER_DIR" third_party/whisper.cpp/models
mv third_party/whisper.cpp/models/ggml-model.bin "$OUTPUT_MODEL"

echo "Egyptian Whisper model ready: $OUTPUT_MODEL"
