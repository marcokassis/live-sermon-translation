#!/usr/bin/env python3.11

from __future__ import annotations

import json
import os
import re
import signal
import subprocess
import tempfile
import threading
import time
from dataclasses import dataclass, field
from datetime import datetime
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any

os.environ.setdefault("KMP_DUPLICATE_LIB_OK", "TRUE")

import argostranslate.translate
import requests


ROOT = Path(__file__).resolve().parent.parent
CONFIG_PATH = ROOT / "config" / "app.config.json"
EXAMPLE_CONFIG_PATH = ROOT / "config" / "app.config.json.example"
OPERATOR_HTML = ROOT / "web" / "operator.html"
PROJECTION_HTML = ROOT / "web" / "projection.html"
DEFAULT_CONFIG = {
    "http": {"host": "127.0.0.1", "port": 8090},
    "session": {
        "source_language": "ar",
        "target_language": "en",
        "session_mode": "translate",
        "mode": "fast",
        "microphone": "default",
        "microphone_device_id": "",
        "pause_threshold_seconds": 7.0,
        "chunk_seconds": {"fast": 3.0, "standard": 5.0, "egyptian": 6.0},
    },
    "whisper": {
        "binary_path": "third_party/whisper.cpp/build/bin/whisper-server",
        "host": "127.0.0.1",
        "port": 8178,
        "threads": 4,
        "prefer_gpu": True,
        "flash_attn": True,
        "models": {
            "fast": "third_party/whisper.cpp/models/ggml-base.bin",
            "standard": "third_party/whisper.cpp/models/ggml-small.bin",
            "egyptian": "third_party/whisper.cpp/models/ggml-medium-egy.bin",
        },
        "prompts": {
            "ar": "هذه عظة كنسية مسيحية باللهجة المصرية. المصطلحات المحتملة: والدة الإله، ضابط الكل، القداس، الإنجيل، التناول، القديس، الثالوث، التجسد.",
            "en": "This is a Christian church sermon. Likely terms include Theotokos, Pantocrator, liturgy, Gospel, communion, saint, Trinity, incarnation.",
        },
    },
    "asr": {
        "egyptian_backend": "faster_whisper",
        "faster_whisper": {
            "model": "nabbra/whisper-medium-egyptian-arabic-ct2",
            "download_root": "third_party/hf-models/faster-whisper",
            "device": "cpu",
            "compute_type": "int8",
            "beam_size": 5,
            "vad_filter": True,
            "initial_prompt": "هذه عظة كنسية مسيحية باللهجة المصرية. اكتب النص العربي بحروف عربية فقط وليس بحروف إنجليزية. أمثلة: في كنيستنا، ربنا، الكنيسة، القداس، الإنجيل، التناول، والدة الإله، ضابط الكل.",
            "hotwords": "في كنيستنا ربنا الكنيسة القداس الإنجيل التناول والدة الإله ضابط الكل الثالوث التجسد",
            "fallback_model": "large-v3-turbo",
            "fallback_on_latin_ratio": 0.15,
        },
    },
    "translation": {
        "backend": "argos",
        "arabic_script_repairs": {
            "fe kenisetna": "في كنيستنا",
            "fi kenisetna": "في كنيستنا",
            "fe kenestna": "في كنيستنا",
            "fi kenestna": "في كنيستنا",
            "fe kenistan": "في كنيستنا",
            "fi kenistan": "في كنيستنا",
            "kenisetna": "كنيستنا",
            "kenestna": "كنيستنا",
            "kenistan": "كنيستنا",
            "rabena": "ربنا",
            "rabbena": "ربنا",
            "el kanisa": "الكنيسة",
            "el kenisa": "الكنيسة",
            "el kenesa": "الكنيسة"
        },
        "egyptian_arabic_normalization": {
            "إحنا": "نحن",
            "احنا": "نحن",
            "إنت": "أنت",
            "انت": "أنت",
            "إنتوا": "أنتم",
            "انتوا": "أنتم",
            "عايز": "أريد",
            "عاوزه": "أريد",
            "عاوز": "أريد",
            "عايزين": "نريد",
            "عاوزين": "نريد",
            "مش": "ليس",
            "ليه": "لماذا",
            "إزاي": "كيف",
            "ازاي": "كيف",
            "علشان": "لأن",
            "عشان": "لأن",
            "ده": "هذا",
            "دي": "هذه",
            "دول": "هؤلاء",
            "لسه": "ما زال"
        }
    },
    "glossary_paths": [
        "config/glossary.ar-en.json",
        "config/glossary.en-ar.json",
    ],
    "recording": {
        "enabled": False,
        "output_dir": "sessions",
        "save_transcript": True,
        "save_translation": True,
        "save_segments_jsonl": True,
        "filename_prefix": "",
    },
}


def merge_dict(base: dict[str, Any], incoming: dict[str, Any]) -> dict[str, Any]:
    merged = dict(base)
    for key, value in incoming.items():
        if isinstance(value, dict) and isinstance(merged.get(key), dict):
            merged[key] = merge_dict(merged[key], value)
        else:
            merged[key] = value
    return merged


def load_json(path: Path, fallback: dict[str, Any]) -> dict[str, Any]:
    if not path.exists():
        return json.loads(json.dumps(fallback))
    return merge_dict(json.loads(json.dumps(fallback)), json.loads(path.read_text(encoding="utf-8")))


def save_json(path: Path, payload: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def utc_iso() -> str:
    return datetime.utcnow().replace(microsecond=0).isoformat() + "Z"


def safe_name(value: str) -> str:
    cleaned = re.sub(r"[^A-Za-z0-9_.-]+", "-", value.strip())
    return cleaned.strip("-") or "session"


@dataclass(order=True)
class GlossaryEntry:
    priority: int
    source_phrase: str = field(compare=False)
    target_phrase: str = field(compare=False)
    direction: str = field(default="both", compare=False)
    protected_term: bool = field(default=False, compare=False)


class Glossary:
    def __init__(self, paths: list[Path]) -> None:
        self.entries: list[GlossaryEntry] = []
        for path in paths:
            if path.exists():
                self._load(path)
        self.entries.sort(reverse=True)

    def _load(self, path: Path) -> None:
        for raw in json.loads(path.read_text(encoding="utf-8")):
            source = raw.get("source_phrase", "").strip()
            if not source:
                continue
            self.entries.append(
                GlossaryEntry(
                    priority=int(raw.get("priority", 0)),
                    source_phrase=source,
                    target_phrase=raw.get("target_phrase", "").strip(),
                    direction=raw.get("direction", "both"),
                    protected_term=bool(raw.get("protected_term", False)),
                )
            )

    def exact_match(self, text: str, direction: str) -> str | None:
        normalized = text.strip()
        for entry in self.entries:
            if entry.direction not in ("both", direction):
                continue
            if normalized == entry.source_phrase:
                return entry.source_phrase if entry.protected_term else entry.target_phrase
        return None

    def protect_terms(self, text: str, direction: str) -> tuple[str, dict[str, str]]:
        replaced = text
        placeholders: dict[str, str] = {}
        placeholder_index = 0
        for entry in self.entries:
            if entry.direction not in ("both", direction):
                continue
            if entry.source_phrase not in replaced:
                continue
            token = f"QZXTERM{placeholder_index}END"
            placeholder_index += 1
            placeholders[token] = entry.source_phrase if entry.protected_term else entry.target_phrase
            replaced = replaced.replace(entry.source_phrase, token)
        return replaced, placeholders

    @staticmethod
    def restore_terms(text: str, placeholders: dict[str, str]) -> str:
        restored = text
        for token, target in placeholders.items():
            restored = restored.replace(token, target)
        return restored


class Translator:
    def __init__(self, glossary: Glossary, config: dict[str, Any]) -> None:
        self.glossary = glossary
        self.config = config
        self.languages = {lang.code: lang for lang in argostranslate.translate.get_installed_languages()}

    def translate(self, text: str, source_language: str, target_language: str) -> str:
        direction = f"{source_language}->{target_language}"
        exact = self.glossary.exact_match(text, direction)
        if exact is not None:
            return exact

        source = self.languages.get(source_language)
        target = self.languages.get(target_language)
        if source is None or target is None:
            raise RuntimeError(f"unsupported translation pair: {direction}")

        prepared_text = self._prepare_input(text, source_language, target_language)
        placeholder_text, placeholders = self.glossary.protect_terms(prepared_text, direction)
        translated = source.get_translation(target).translate(placeholder_text)
        return self.glossary.restore_terms(translated.strip(), placeholders)

    def _prepare_input(self, text: str, source_language: str, target_language: str) -> str:
        prepared = " ".join(text.split()).strip()
        if source_language == "ar" and target_language == "en":
            prepared = normalize_arabic_text(prepared)
            prepared = apply_egyptian_normalization(
                prepared,
                self.config.get("egyptian_arabic_normalization", {}),
            )
        return prepared


ARABIC_DIACRITICS_RE = re.compile(r"[\u0610-\u061A\u064B-\u065F\u0670\u06D6-\u06ED]")
ARABIC_LETTER_RE = re.compile(r"[\u0600-\u06FF]")
LATIN_LETTER_RE = re.compile(r"[A-Za-z]")


def normalize_arabic_text(text: str) -> str:
    normalized = ARABIC_DIACRITICS_RE.sub("", text)
    normalized = normalized.replace("ـ", "")
    translation_table = str.maketrans({
        "أ": "ا",
        "إ": "ا",
        "آ": "ا",
        "ى": "ي",
        "ؤ": "و",
        "ئ": "ي",
    })
    normalized = normalized.translate(translation_table)
    return " ".join(normalized.split()).strip()


def apply_egyptian_normalization(text: str, replacements: dict[str, str]) -> str:
    normalized = text
    for source_phrase in sorted(replacements, key=len, reverse=True):
        target_phrase = replacements[source_phrase]
        normalized = re.sub(
            rf"(?<!\w){re.escape(source_phrase)}(?!\w)",
            target_phrase,
            normalized,
        )
    normalized = re.sub(r"(?<!\w)هن([ء-ي]{2,})(?!\w)", r"سن\1", normalized)
    normalized = re.sub(r"(?<!\w)(أريد|نريد|يريد|تريد|نحب|أحب|يحب)\s+(?!أن\b)([ء-ي]{2,})(?!\w)", r"\1 أن \2", normalized)
    return normalized


def latin_ratio(text: str) -> float:
    letters = ARABIC_LETTER_RE.findall(text) + LATIN_LETTER_RE.findall(text)
    if not letters:
        return 0.0
    return len(LATIN_LETTER_RE.findall(text)) / len(letters)


def repair_arabic_script(text: str, replacements: dict[str, str]) -> str:
    if not LATIN_LETTER_RE.search(text):
        return text
    repaired = text
    for source_phrase in sorted(replacements, key=len, reverse=True):
        target_phrase = replacements[source_phrase]
        repaired = re.sub(
            rf"(?<![A-Za-z]){re.escape(source_phrase)}(?![A-Za-z])",
            target_phrase,
            repaired,
            flags=re.IGNORECASE,
        )
    repaired = re.sub(r"(?<![A-Za-z])fi(?![A-Za-z])", "في", repaired, flags=re.IGNORECASE)
    repaired = re.sub(r"(?<![A-Za-z])fe(?![A-Za-z])", "في", repaired, flags=re.IGNORECASE)
    return " ".join(repaired.split()).strip()


class WhisperProcess:
    def __init__(self, config: dict[str, Any]) -> None:
        self.config = config
        self.process: subprocess.Popen[str] | None = None
        self.current_mode: str | None = None
        self.log_path = ROOT / "runtime" / "whisper-server.log"

    def ensure_started(self, mode: str) -> str:
        requested_mode = mode
        model_path = ROOT / self.config["models"].get(mode, "")
        if not model_path.exists() and mode == "egyptian":
            mode = "standard"
            model_path = ROOT / self.config["models"][mode]

        if self.process and self.process.poll() is None and self.current_mode == mode:
            self.last_effective_mode = mode
            return mode
        self.stop()

        binary_path = ROOT / self.config["binary_path"]
        if not binary_path.exists():
            raise RuntimeError(f"whisper-server binary not found: {binary_path}")
        if not model_path.exists():
            raise RuntimeError(f"whisper model not found for mode '{requested_mode}': {model_path}")

        prefer_gpu = bool(self.config.get("prefer_gpu", True))
        attempts = [prefer_gpu] if not prefer_gpu else [True, False]
        last_error: Exception | None = None
        for use_gpu in attempts:
            try:
                self._launch(binary_path, model_path, mode, use_gpu)
                return mode
            except Exception as error:
                last_error = error
                self.stop()
        raise RuntimeError(str(last_error))

    def _launch(self, binary_path: Path, model_path: Path, mode: str, use_gpu: bool) -> None:
        command = [
            str(binary_path),
            "--host",
            self.config["host"],
            "--port",
            str(self.config["port"]),
            "-m",
            str(model_path),
            "-t",
            str(self.config.get("threads", 4)),
            "-nt",
            "-fa" if self.config.get("flash_attn", True) else "-nfa",
        ]
        if not use_gpu:
            command.append("-ng")

        self.log_path.parent.mkdir(parents=True, exist_ok=True)
        with self.log_path.open("a", encoding="utf-8") as log_file:
            log_file.write(f"\n=== launching whisper-server mode={mode} gpu={int(use_gpu)} ===\n")
        log_file = self.log_path.open("a", encoding="utf-8")
        self.process = subprocess.Popen(
            command,
            cwd=ROOT,
            stdout=log_file,
            stderr=subprocess.STDOUT,
            text=True,
            start_new_session=True,
        )
        self.current_mode = mode
        self._wait_until_ready()

    def _wait_until_ready(self) -> None:
        base_url = f"http://{self.config['host']}:{self.config['port']}/"
        deadline = time.time() + 30
        last_error: Exception | None = None
        while time.time() < deadline:
            if self.process and self.process.poll() is not None:
                raise RuntimeError("whisper-server exited during startup")
            try:
                response = requests.get(base_url, timeout=1)
                if response.ok:
                    return
            except Exception as error:  # pragma: no cover - startup retries
                last_error = error
            time.sleep(0.25)
        raise RuntimeError(f"whisper-server did not become ready: {last_error}")

    def stop(self) -> None:
        if not self.process:
            return
        if self.process.poll() is None:
            try:
                os.killpg(os.getpgid(self.process.pid), signal.SIGTERM)
            except ProcessLookupError:
                pass
            try:
                self.process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                os.killpg(os.getpgid(self.process.pid), signal.SIGKILL)
                self.process.wait(timeout=5)
        self.process = None
        self.current_mode = None

    def transcribe(self, wav_bytes: bytes, language: str) -> str:
        if not wav_bytes:
            return ""
        prompt = self.config.get("prompts", {}).get(language, "")
        response = requests.post(
            f"http://{self.config['host']}:{self.config['port']}/inference",
            files={"file": ("chunk.wav", wav_bytes, "audio/wav")},
            data={
                "response_format": "json",
                "language": language,
                "temperature": "0.0",
                "temperature_inc": "0.2",
                "prompt": prompt,
            },
            timeout=120,
        )
        response.raise_for_status()
        payload = response.json()
        if isinstance(payload, dict):
            if "text" in payload:
                return str(payload["text"]).strip()
            if "segments" in payload:
                return " ".join(str(segment.get("text", "")).strip() for segment in payload["segments"]).strip()
        return str(payload).strip()


class FasterWhisperProcess:
    def __init__(self, config: dict[str, Any]) -> None:
        self.config = config
        self.models: dict[str, Any] = {}
        self.model_name = str(config.get("model", "nabbra/whisper-medium-egyptian-arabic-ct2"))
        self.lock = threading.RLock()

    def ensure_ready(self, model_name: str | None = None) -> None:
        self._model(model_name or self.model_name)

    def _model(self, model_name: str) -> Any:
        with self.lock:
            if model_name in self.models:
                return self.models[model_name]
            try:
                from faster_whisper import WhisperModel
            except ImportError as error:
                raise RuntimeError("faster-whisper is not installed; run scripts/bootstrap.sh") from error

            download_root = ROOT / str(self.config.get("download_root", "third_party/hf-models/faster-whisper"))
            download_root.mkdir(parents=True, exist_ok=True)
            self.models[model_name] = WhisperModel(
                model_name,
                device=str(self.config.get("device", "cpu")),
                compute_type=str(self.config.get("compute_type", "int8")),
                download_root=str(download_root),
                cpu_threads=int(self.config.get("cpu_threads", os.cpu_count() or 4)),
                num_workers=int(self.config.get("num_workers", 1)),
            )
            return self.models[model_name]

    def transcribe(self, wav_bytes: bytes, language: str) -> str:
        if not wav_bytes:
            return ""
        transcript = self._transcribe_with_model(wav_bytes, language, self.model_name)
        fallback_model = str(self.config.get("fallback_model", "")).strip()
        threshold = float(self.config.get("fallback_on_latin_ratio", 0.15))
        if language == "ar" and fallback_model and latin_ratio(transcript) > threshold:
            retry = self._transcribe_with_model(wav_bytes, language, fallback_model)
            if retry and latin_ratio(retry) < latin_ratio(transcript):
                return retry
        return transcript

    def _transcribe_with_model(self, wav_bytes: bytes, language: str, model_name: str) -> str:
        model = self._model(model_name)
        fd, wav_path = tempfile.mkstemp(prefix="lst-egyptian-", suffix=".wav")
        try:
            with os.fdopen(fd, "wb") as handle:
                handle.write(wav_bytes)
            segments, _info = model.transcribe(
                wav_path,
                language=language,
                task="transcribe",
                beam_size=int(self.config.get("beam_size", 5)),
                vad_filter=bool(self.config.get("vad_filter", True)),
                condition_on_previous_text=bool(self.config.get("condition_on_previous_text", False)),
                temperature=0.0,
                initial_prompt=str(self.config.get("initial_prompt", "")) or None,
                hotwords=str(self.config.get("hotwords", "")) or None,
            )
            return " ".join(segment.text.strip() for segment in segments if segment.text.strip()).strip()
        finally:
            try:
                os.unlink(wav_path)
            except FileNotFoundError:
                pass


class AppState:
    def __init__(self, config_path: Path) -> None:
        if not config_path.exists() and EXAMPLE_CONFIG_PATH.exists():
            save_json(config_path, load_json(EXAMPLE_CONFIG_PATH, DEFAULT_CONFIG))
        self.config_path = config_path
        self.config = load_json(config_path, DEFAULT_CONFIG)
        glossary_paths = [ROOT / path for path in self.config.get("glossary_paths", [])]
        self.glossary = Glossary(glossary_paths)
        self.translator = Translator(self.glossary, self.config.get("translation", {}))
        self.whisper = WhisperProcess(self.config["whisper"])
        self.faster_whisper = FasterWhisperProcess(self.config.get("asr", {}).get("faster_whisper", {}))
        self.lock = threading.RLock()
        self.running = False
        self.latest_transcript = ""
        self.latest_translation = ""
        self.latest_output = ""
        self.paragraphs: list[dict[str, Any]] = []
        self.segments: list[dict[str, Any]] = []
        self.last_processed_text = ""
        self.last_segment_time = 0.0
        self.next_paragraph_id = 1
        self.next_segment_id = 1
        self.recording_path: Path | None = None
        self.last_error = ""
        self.effective_mode = self.config["session"].get("mode", "fast")
        self.transcription_backend = "whisper.cpp"

    def persist(self) -> None:
        save_json(self.config_path, self.config)

    def update_settings(self, payload: dict[str, Any]) -> None:
        with self.lock:
            session = self.config["session"]
            for key in ("source_language", "target_language", "session_mode", "mode", "microphone", "microphone_device_id"):
                value = payload.get(key)
                if isinstance(value, str):
                    session[key] = value
            if isinstance(payload.get("pause_threshold_seconds"), (int, float)):
                session["pause_threshold_seconds"] = float(payload["pause_threshold_seconds"])
            if isinstance(payload.get("recording"), dict):
                recording = self.config.setdefault("recording", {})
                for key in ("enabled", "save_transcript", "save_translation", "save_segments_jsonl"):
                    if isinstance(payload["recording"].get(key), bool):
                        recording[key] = payload["recording"][key]
                for key in ("output_dir", "filename_prefix"):
                    if isinstance(payload["recording"].get(key), str):
                        recording[key] = payload["recording"][key]
            self.persist()

    def start(self) -> None:
        with self.lock:
            mode = self.config["session"]["mode"]
            use_faster_whisper = self._use_faster_whisper_locked()
        try:
            if use_faster_whisper:
                self.whisper.stop()
                self.faster_whisper.ensure_ready()
                effective_mode = "egyptian"
                transcription_backend = "faster-whisper"
            else:
                effective_mode = self.whisper.ensure_started(mode)
                transcription_backend = "whisper.cpp"
        except Exception as error:
            with self.lock:
                self.running = False
                self.last_error = str(error)
            raise
        with self.lock:
            self.running = True
            self.effective_mode = effective_mode
            self.transcription_backend = transcription_backend
            self.last_error = ""
            self._ensure_recording_started()

    def stop(self) -> None:
        with self.lock:
            self.running = False
        self.whisper.stop()

    def transcribe(self, wav_bytes: bytes) -> str:
        with self.lock:
            language = self.config["session"]["source_language"]
            use_faster_whisper = self._use_faster_whisper_locked()
        if use_faster_whisper:
            return self.faster_whisper.transcribe(wav_bytes, language)
        return self.whisper.transcribe(wav_bytes, language)

    def process_transcript(self, transcript: str) -> dict[str, str]:
        cleaned = " ".join(transcript.split()).strip()
        if not cleaned:
            return {"transcript": "", "translation": "", "output": ""}

        with self.lock:
            if cleaned == self.last_processed_text:
                return {"transcript": self.latest_transcript, "translation": self.latest_translation, "output": self.latest_output}
            source_language = self.config["session"]["source_language"]
            target_language = self.config["session"]["target_language"]
            session_mode = self.config["session"].get("session_mode", "translate")
            translation_config = self.config.get("translation", {})

        if source_language == "ar":
            cleaned = repair_arabic_script(cleaned, translation_config.get("arabic_script_repairs", {}))

        translation = "" if session_mode == "transcribe" else self.translator.translate(cleaned, source_language, target_language)
        output = cleaned if session_mode == "transcribe" else translation
        with self.lock:
            self.last_processed_text = cleaned
            self.latest_transcript = cleaned
            self.latest_translation = translation
            self.latest_output = output
            segment = self._append_segment(cleaned, translation, output)
            self._write_recording()
        return {"transcript": cleaned, "translation": translation, "output": output, "segment": segment}

    def reset_session(self) -> None:
        with self.lock:
            self.latest_transcript = ""
            self.latest_translation = ""
            self.latest_output = ""
            self.paragraphs = []
            self.segments = []
            self.last_processed_text = ""
            self.last_segment_time = 0.0
            self.next_paragraph_id = 1
            self.next_segment_id = 1
            self.recording_path = None

    def _use_faster_whisper_locked(self) -> bool:
        session = self.config["session"]
        asr_config = self.config.get("asr", {})
        return (
            session.get("source_language") == "ar"
            and session.get("mode") == "egyptian"
            and asr_config.get("egyptian_backend", "faster_whisper") == "faster_whisper"
        )

    def _append_segment(self, transcript: str, translation: str, output: str) -> dict[str, Any]:
        now = time.time()
        pause_threshold = float(self.config["session"].get("pause_threshold_seconds", 7.0))
        needs_new_paragraph = not self.paragraphs or (self.last_segment_time and now - self.last_segment_time >= pause_threshold)
        if needs_new_paragraph:
            paragraph = {
                "id": self.next_paragraph_id,
                "created_at": utc_iso(),
                "updated_at": utc_iso(),
                "transcript_text": "",
                "translation_text": "",
                "output_text": "",
                "is_current": True,
            }
            self.next_paragraph_id += 1
            for existing in self.paragraphs:
                existing["is_current"] = False
            self.paragraphs.append(paragraph)
        paragraph = self.paragraphs[-1]
        paragraph["transcript_text"] = join_sentence(paragraph["transcript_text"], transcript)
        paragraph["translation_text"] = join_sentence(paragraph["translation_text"], translation)
        paragraph["output_text"] = join_sentence(paragraph["output_text"], output)
        paragraph["updated_at"] = utc_iso()
        paragraph["is_current"] = True

        segment = {
            "id": self.next_segment_id,
            "paragraph_id": paragraph["id"],
            "created_at": utc_iso(),
            "transcript": transcript,
            "translation": translation,
            "output": output,
        }
        self.next_segment_id += 1
        self.segments.append(segment)
        self.segments = self.segments[-200:]
        self.last_segment_time = now
        return segment

    def _ensure_recording_started(self) -> None:
        recording = self.config.get("recording", {})
        if not recording.get("enabled") or self.recording_path is not None:
            return
        prefix = safe_name(recording.get("filename_prefix", ""))
        timestamp = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
        folder_name = f"{prefix}-{timestamp}" if prefix != "session" else timestamp
        output_dir = ROOT / recording.get("output_dir", "sessions")
        self.recording_path = output_dir / folder_name
        self.recording_path.mkdir(parents=True, exist_ok=True)

    def _write_recording(self) -> None:
        recording = self.config.get("recording", {})
        if not recording.get("enabled"):
            return
        self._ensure_recording_started()
        if self.recording_path is None:
            return
        if recording.get("save_transcript", True):
            (self.recording_path / "transcript.txt").write_text(
                "\n\n".join(p["transcript_text"] for p in self.paragraphs if p["transcript_text"]).strip() + "\n",
                encoding="utf-8",
            )
        if recording.get("save_translation", True) and any(p["translation_text"] for p in self.paragraphs):
            (self.recording_path / "translation.txt").write_text(
                "\n\n".join(p["translation_text"] for p in self.paragraphs if p["translation_text"]).strip() + "\n",
                encoding="utf-8",
            )
        (self.recording_path / "session.md").write_text(self._session_markdown(), encoding="utf-8")
        if recording.get("save_segments_jsonl", True):
            (self.recording_path / "segments.jsonl").write_text(
                "".join(json.dumps(segment, ensure_ascii=False) + "\n" for segment in self.segments),
                encoding="utf-8",
            )

    def _session_markdown(self) -> str:
        session = self.config["session"]
        lines = [
            "# Sermon Session",
            "",
            f"- Mode: {session.get('session_mode', 'translate')}",
            f"- Source: {session.get('source_language')}",
            f"- Target: {session.get('target_language')}",
            "",
        ]
        for paragraph in self.paragraphs:
            if paragraph["transcript_text"]:
                lines.extend(["## Transcript", "", paragraph["transcript_text"], ""])
            if paragraph["translation_text"]:
                lines.extend(["## Translation", "", paragraph["translation_text"], ""])
        return "\n".join(lines).strip() + "\n"

    def status(self) -> dict[str, Any]:
        with self.lock:
            session = self.config["session"]
            whisper = self.config["whisper"]
            chunk_seconds = session.get("chunk_seconds", {}).get(self.effective_mode or session["mode"], 4.0)
            recording = self.config.get("recording", {})
            return {
                "running": self.running,
                "source_language": session["source_language"],
                "target_language": session["target_language"],
                "session_mode": session.get("session_mode", "translate"),
                "mode": session["mode"],
                "effective_mode": self.effective_mode,
                "microphone": session.get("microphone", "default"),
                "microphone_device_id": session.get("microphone_device_id", ""),
                "pause_threshold_seconds": float(session.get("pause_threshold_seconds", 7.0)),
                "chunk_seconds": chunk_seconds,
                "latest_transcript": self.latest_transcript,
                "latest_translation": self.latest_translation,
                "latest_output": self.latest_output,
                "paragraphs": list(self.paragraphs),
                "segments": list(self.segments[-30:]),
                "projection_lines": [p["output_text"] for p in self.paragraphs if p["output_text"]],
                "transcription_backend": self.transcription_backend,
                "translation_backend": self.config["translation"]["backend"],
                "whisper_url": f"http://{whisper['host']}:{whisper['port']}",
                "last_error": self.last_error,
                "recording": {
                    "enabled": bool(recording.get("enabled", False)),
                    "output_dir": recording.get("output_dir", "sessions"),
                    "save_transcript": bool(recording.get("save_transcript", True)),
                    "save_translation": bool(recording.get("save_translation", True)),
                    "save_segments_jsonl": bool(recording.get("save_segments_jsonl", True)),
                    "filename_prefix": recording.get("filename_prefix", ""),
                    "current_path": str(self.recording_path) if self.recording_path else "",
                },
            }


def join_sentence(existing: str, addition: str) -> str:
    addition = addition.strip()
    if not addition:
        return existing
    if not existing:
        return addition
    separator = "" if existing.endswith((" ", "\n")) else " "
    return existing + separator + addition


STATE = AppState(CONFIG_PATH)


class AppHandler(BaseHTTPRequestHandler):
    server_version = "LiveSermonTranslation/1.0"

    def do_GET(self) -> None:  # noqa: N802
        try:
            if self.path == "/":
                self._send_file(OPERATOR_HTML, "text/html; charset=utf-8")
                return
            if self.path == "/projection":
                self._send_file(PROJECTION_HTML, "text/html; charset=utf-8")
                return
            if self.path == "/api/status":
                self._send_json(STATE.status())
                return
            self.send_error(HTTPStatus.NOT_FOUND, "Not found")
        except Exception as error:
            self._send_json({"error": str(error)}, status=500)

    def do_POST(self) -> None:  # noqa: N802
        try:
            if self.path == "/api/settings":
                STATE.update_settings(self._json_body())
                self._send_json({"ok": True})
                return
            if self.path == "/api/start":
                STATE.start()
                self._send_json({"ok": True, "status": STATE.status()})
                return
            if self.path == "/api/stop":
                STATE.stop()
                self._send_json({"ok": True})
                return
            if self.path == "/api/demo/phrase":
                payload = self._json_body()
                self._send_json(STATE.process_transcript(payload.get("text", "")))
                return
            if self.path == "/api/session/reset":
                STATE.reset_session()
                self._send_json({"ok": True, "status": STATE.status()})
                return
            if self.path == "/api/transcribe":
                STATE.start()
                wav_bytes = self._raw_body()
                transcript = STATE.transcribe(wav_bytes)
                self._send_json(STATE.process_transcript(transcript))
                return
            self.send_error(HTTPStatus.NOT_FOUND, "Not found")
        except Exception as error:
            self._send_json({"error": str(error)}, status=500)

    def log_message(self, fmt: str, *args: Any) -> None:
        return

    def _raw_body(self) -> bytes:
        length = int(self.headers.get("Content-Length", "0"))
        return self.rfile.read(length)

    def _json_body(self) -> dict[str, Any]:
        raw = self._raw_body()
        if not raw:
            return {}
        return json.loads(raw.decode("utf-8"))

    def _send_json(self, payload: dict[str, Any], status: int = 200) -> None:
        body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _send_file(self, path: Path, content_type: str) -> None:
        body = path.read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def main() -> None:
    host = STATE.config["http"]["host"]
    port = int(STATE.config["http"]["port"])
    server = ThreadingHTTPServer((host, port), AppHandler)
    try:
        server.serve_forever()
    finally:
        STATE.stop()


if __name__ == "__main__":
    main()
