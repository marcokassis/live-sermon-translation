# Third-Party Dependencies

This repository intentionally does not commit downloaded dependencies, build outputs, Python virtual environments, or model files.

## whisper.cpp

`scripts/bootstrap.sh` clones `whisper.cpp` into:

```text
third_party/whisper.cpp
```

The setup script also builds `whisper-server` and downloads the Whisper `base` and `small` multilingual models.

`scripts/setup-egyptian-whisper.sh` optionally downloads a Whisper-compatible Egyptian Arabic model from Hugging Face and converts it to:

```text
third_party/whisper.cpp/models/ggml-medium-egy.bin
```

This optional setup requires `git-lfs` because Hugging Face model weights are stored through Git LFS.

Reason: `whisper.cpp` is an actively maintained upstream project, and the downloaded model files are hundreds of megabytes. Keeping them out of this repository keeps clones fast and avoids storing generated artifacts in Git.

## Argos Translate

`scripts/bootstrap.sh` creates a local Python 3.11 virtual environment and installs:

```text
argostranslate==1.9.6
numpy<2
requests
```

The Arabic-English and English-Arabic Argos model packages are downloaded into the local Argos package cache during bootstrap.

Reason: virtual environments and downloaded model packages are machine-specific generated artifacts. They should be recreated during setup, not committed.
