#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v python3.11 >/dev/null 2>&1; then
  echo "python3.11 is required" >&2
  exit 1
fi

if [ ! -d third_party/whisper.cpp ]; then
  git clone https://github.com/ggml-org/whisper.cpp third_party/whisper.cpp
fi

python3.11 -m venv .venv311
.venv311/bin/pip install --upgrade pip
.venv311/bin/pip install "numpy<2" argostranslate==1.9.6 requests faster-whisper

cmake -S third_party/whisper.cpp -B third_party/whisper.cpp/build -DWHISPER_BUILD_EXAMPLES=ON
cmake --build third_party/whisper.cpp/build --target whisper-server

bash third_party/whisper.cpp/models/download-ggml-model.sh base
bash third_party/whisper.cpp/models/download-ggml-model.sh small

echo "Optional but recommended: run scripts/setup-egyptian-whisper.sh to pre-download the Egyptian Arabic ASR model."

OMP_NUM_THREADS=1 .venv311/bin/python - <<'PY'
import argostranslate.package

argostranslate.package.update_package_index()
packages = argostranslate.package.get_available_packages()
for source, target in [('ar', 'en'), ('en', 'ar')]:
    package = next(p for p in packages if p.from_code == source and p.to_code == target)
    path = package.download()
    argostranslate.package.install_from_path(path)
    print(f"installed {source}->{target}")
PY

if [ ! -f config/app.config.json ] && [ -f config/app.config.json.example ]; then
  cp config/app.config.json.example config/app.config.json
fi

echo "bootstrap complete"
