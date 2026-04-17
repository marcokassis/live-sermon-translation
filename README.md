# Live Sermon Translation

Local sermon captioning and translation for church projection workflows. The production runtime uses `whisper.cpp` for speech-to-text, `Argos Translate` for offline Arabic/English translation, editable JSON glossary files for fixed theological terms, and a browser-based operator/projection interface.

## Production stack

- `whisper.cpp` HTTP server for transcription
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
- Fast and standard Whisper modes

The older C++ scaffold is still in `src/`, but the production run path is the Python 3.11 runtime because it cleanly handles browser audio proxying, Whisper process control, and offline translation in one place.

## One-time setup

```bash
./scripts/bootstrap.sh
```

That script will:

- create `.venv311`
- install the Python translation runtime
- build `third_party/whisper.cpp/build/bin/whisper-server`
- download the `base` and `small` Whisper multilingual models
- install the offline `ar->en` and `en->ar` Argos models
- create `config/app.config.json` if it does not exist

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

Edit `config/app.config.json` if you want different model paths, ports, or chunk timings.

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
- `whisper.cpp` is local and does not require internet after setup is complete.
- Argos Translate is also local and does not require internet after setup is complete.
