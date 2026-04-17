# Third-Party Dependencies

This repository intentionally does not commit downloaded dependencies, build outputs, Python virtual environments, or model files.

## whisper.cpp

`scripts/bootstrap.sh` clones `whisper.cpp` into:

```text
third_party/whisper.cpp
```

The setup script also builds `whisper-server` and downloads the Whisper `base` and `small` multilingual models.

Reason: `whisper.cpp` is an actively maintained upstream project, and the downloaded model files are hundreds of megabytes. Keeping them out of this repository keeps clones fast and avoids storing generated artifacts in Git.

## Faster Whisper Egyptian Arabic

`scripts/bootstrap.sh` installs the Faster Whisper runtime. `scripts/setup-egyptian-whisper.sh` optionally pre-downloads the Egyptian Arabic CTranslate2 model:

```text
third_party/hf-models/faster-whisper
```

The default model is `nabbra/whisper-medium-egyptian-arabic-ct2`, a Faster Whisper compatible conversion of `MAdel121/whisper-medium-egy`. The setup script can also cache `large-v3-turbo`, which the runtime uses as a quality fallback when the Egyptian model emits romanized Arabic.

Reason: model weights are generated/downloaded artifacts and should not be committed. They can be recreated from the setup script and are machine-specific in size and cache layout.

## Argos Translate

`scripts/bootstrap.sh` creates a local Python 3.11 virtual environment and installs:

```text
argostranslate==1.9.6
numpy<2
requests
faster-whisper
```

The Arabic-English and English-Arabic Argos model packages are downloaded into the local Argos package cache during bootstrap.

Reason: virtual environments and downloaded model packages are machine-specific generated artifacts. They should be recreated during setup, not committed.
