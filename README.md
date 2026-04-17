# Live Sermon Translation

Local sermon captioning and translation for church projection workflows. The production runtime uses `whisper.cpp` for general speech-to-text, Faster Whisper for Egyptian Arabic ASR, `Argos Translate` for offline Arabic/English translation, editable JSON glossary files for fixed theological terms, and a browser-based operator/projection interface.

## Production stack

- `whisper.cpp` HTTP server for transcription
- Faster Whisper with an Egyptian Arabic fine-tuned model for Arabic source sermons
- Python 3.11 local control server in `runtime/server.py`
- Browser microphone capture with WAV chunk upload
- Argos Translate offline `ar->en` and `en->ar` models
- JSON glossary files for fixed term mapping

## Current status

This repository now contains a real local runtime, not just the original C++ scaffold:

- Live microphone capture from the operator browser
- Real local `whisper.cpp` transcription
- Real local Arabic/English translation
- Projection page for congregation screens
- Persistent settings in `config/app.config.json`
- Fast, standard, and Egyptian Arabic ASR modes
- Transcribe-only mode for ASR testing or sermon transcripts
- Optional session saving for transcript, translation, Markdown, and JSONL segment files
- Natural paragraph-style projection with older paragraphs fading upward

The older C++ scaffold is still in `src/`, but the production run path is the Python 3.11 runtime because it cleanly handles browser audio proxying, Whisper process control, and offline translation in one place.

## Requirements

- macOS or Linux
- Python 3.11
- `git`
- `cmake`
- A Chromium-based browser is recommended for the operator page and microphone capture
- Internet access during setup only, for dependencies and model downloads

## One-time setup

```bash
./scripts/bootstrap.sh
```

That script will:

- create `.venv311`
- install the Python translation runtime
- build `third_party/whisper.cpp/build/bin/whisper-server`
- download the `base` and `small` Whisper multilingual models
- install Faster Whisper for the Egyptian Arabic mode
- install the offline `ar->en` and `en->ar` Argos models
- create `config/app.config.json` if it does not exist

For best Egyptian Arabic quality, also run:

```bash
./scripts/setup-egyptian-whisper.sh
```

This pre-downloads the Egyptian Arabic model and `large-v3-turbo` fallback so the first live session does not pause to download models.

Downloaded third-party source, model files, build output, and Python virtual environments are intentionally ignored by Git. See `THIRD_PARTY.md`.

## Run

```bash
./scripts/run-local.sh
```

Then open:

- `http://127.0.0.1:8090/`
- `http://127.0.0.1:8090/projection`

## Operator workflow

1. Open the operator page.
2. Choose source language, target language, mode, and microphone.
3. Click `Save Settings`.
4. Click `Start Session`.
5. Allow microphone access in the browser.
6. Open `/projection` on the church TV or projector browser and make it fullscreen.

## Modes

- `fast`: uses `ggml-base.bin` with 3-second chunks
- `standard`: uses `ggml-small.bin` with 5-second chunks
- `egyptian`: uses `nabbra/whisper-medium-egyptian-arabic-ct2`, a Faster Whisper/CTranslate2 conversion of the Egyptian Arabic fine-tuned `MAdel121/whisper-medium-egy`, with 6-second chunks

For Arabic source sermons, use `egyptian`. For English source sermons, use `fast` or `standard`.

Edit `config/app.config.json` if you want different model paths, ports, or chunk timings.

## Egyptian Arabic ASR Model

The `egyptian` mode is the recommended mode for Arabic source sermons in Egyptian dialect. It uses:

```text
nabbra/whisper-medium-egyptian-arabic-ct2
```

Pre-download it before church use:

```bash
./scripts/setup-egyptian-whisper.sh
```

This caches the Egyptian model and the `large-v3-turbo` quality fallback under `third_party/hf-models/faster-whisper`. If you skip this step, the first use of Egyptian mode will download missing models automatically and may take several minutes.

The primary model is a CTranslate2/Faster Whisper conversion of a Whisper Medium model fine-tuned for Egyptian Arabic. The original model card reports validation WER around 18% on its Egyptian Arabic validation set. The runtime also prompts the model to produce Arabic script, repairs common romanized Egyptian artifacts before translation, and retries with `large-v3-turbo` when an Arabic segment contains too much Latin text. Quality can still degrade with noisy microphones, echo, music, or very far-field audio, so use the cleanest direct microphone feed available.

## Transcription Mode

Use `Session mode → Transcribe only` in the operator page to skip translation. In this mode, the projection page shows the source-language transcript. This is useful for diagnosing whether a problem is ASR or translation, and for saving sermon transcripts.

## Saving Sessions

Enable `Save session output` in the operator page to write files under `sessions/` by default. Saved session folders may include:

- `transcript.txt`
- `translation.txt`
- `session.md`
- `segments.jsonl`

The `sessions/` folder is ignored by Git.

## Glossary format

Each glossary file is a JSON array:

```json
{
  "source_phrase": "Theotokos",
  "target_phrase": "والدة الإله",
  "direction": "en->ar",
  "protected_term": false,
  "priority": 100
}
```

Fields:

- `source_phrase`: source-side phrase to match
- `target_phrase`: forced target-side phrase
- `direction`: `ar->en`, `en->ar`, or `both`
- `protected_term`: keep the source phrase unchanged instead of translating it
- `priority`: higher values apply first

The runtime protects glossary phrases before translation and restores the canonical target phrase afterward, so fixed theological terms can survive inside larger sentences.

## Important files

- `runtime/server.py`: production local server
- `web/operator.html`: operator UI
- `web/projection.html`: projection UI
- `config/app.config.json`: local runtime settings
- `config/glossary.ar-en.json`: Arabic to English term overrides
- `config/glossary.en-ar.json`: English to Arabic term overrides

## Notes

- This runtime assumes the sermon stays in one selected source language per session.
- Browser microphone permissions are required because audio is captured from the operator page.
- `whisper.cpp`, Faster Whisper, and Argos Translate are local and do not require internet after setup is complete.
