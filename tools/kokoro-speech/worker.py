"""Offline chat speech worker. Stdin is framed binary, stdout is one status byte per request."""

import io
import logging
import os
from pathlib import Path
import re
import sys
import textwrap
import unicodedata
import wave


# Wire indices match ChatSpeechLua.cpp. Preserve the original four first.
VOICES = (
    "af_heart", "bf_emma", "af_bella", "am_michael",
    "af_alloy", "af_aoede", "af_jessica", "af_kore", "af_nicole", "af_nova", "af_river", "af_sarah", "af_sky",
    "am_adam", "am_echo", "am_eric", "am_fenrir", "am_liam", "am_onyx", "am_puck", "am_santa",
    "bf_alice", "bf_isabella", "bf_lily", "bm_daniel", "bm_fable", "bm_george", "bm_lewis",
)
SAMPLE_RATE = 24000
MAX_PAYLOAD = 3 + 2048
MAX_SECONDS = 20


def load_model():
    import onnxruntime as ort
    from kokoro_onnx import Kokoro

    folder = Path(__file__).resolve().parent
    options = ort.SessionOptions()
    options.intra_op_num_threads = 2
    options.execution_mode = ort.ExecutionMode.ORT_SEQUENTIAL
    options.add_session_config_entry("session.intra_op.allow_spinning", "0")
    session = ort.InferenceSession(
        str(folder / "kokoro-v1.0.onnx"), sess_options=options, providers=["CPUExecutionProvider"]
    )
    return Kokoro.from_session(session, str(folder / "voices-v1.0.bin"))


def clean_text(text):
    # Strip control and markup characters before passing untrusted chat to eSpeak.
    text = unicodedata.normalize("NFKC", text[:2048])
    text = "".join(c if c.isprintable() and c not in "[]<>{}" else " " for c in text)
    text = re.sub(r"\b(?:(?:https?|ftp)://|www\.)\S+", "link", text, flags=re.I)
    text = re.sub(r"(.)\1{4,}", r"\1\1", text)
    text = re.sub(r"\d{8,}", "number", text)
    text = re.sub(r"\S{40,}", " ", text)
    text = re.sub(r"[^\w\s]{4,}", " ", text)
    return " ".join(text.split())[:240]


def synthesize(model, text, voice=0, volume=100, rate=10):
    """Yield bounded, mono signed 16-bit PCM as soon as each phrase is ready."""
    import numpy as np

    if not (0 <= voice < len(VOICES) and 0 <= volume <= 100 and 0 <= rate <= 20):
        raise ValueError("Invalid speech controls")
    name = VOICES[voice]
    language = "en-us" if name.startswith("a") else "en-gb"
    speed = 2 ** ((rate - 10) / 20)
    remaining = SAMPLE_RATE * MAX_SECONDS
    # A short input (e.g. digits) can expand into a very long pronunciation.
    # Bound the input to each inference as well as the total spoken duration.
    for phrase in textwrap.wrap(clean_text(text), width=80, break_on_hyphens=False):
        if not any(c.isalnum() for c in phrase):
            continue
        sounds = model.tokenizer.phonemize(phrase, language)
        for part in textwrap.wrap(sounds[:300], width=140, break_on_hyphens=False):
            if not any(c.isalpha() for c in part):
                continue
            audio, hz = model.create(part, voice=name, lang=language, speed=speed, is_phonemes=True)
            samples = np.asarray(audio[:remaining], dtype=np.float32).reshape(-1)
            if hz != SAMPLE_RATE or not samples.size or not np.isfinite(samples).all():
                raise ValueError("Invalid speech output")
            yield (np.clip(samples, -1, 1) * (32767 * volume / 100)).astype("<i2").tobytes()
            remaining -= samples.size
            if remaining <= 0:
                return
    if remaining == SAMPLE_RATE * MAX_SECONDS:
        raise ValueError("No speech content")


def play_pcm(pcm):
    import winsound

    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as wav:
        wav.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "not compressed"))
        wav.writeframes(pcm)
    # Synchronous playback keeps the in-memory WAV alive until the last sample.
    winsound.PlaySound(buffer.getvalue(), winsound.SND_MEMORY | winsound.SND_NODEFAULT)


def read_exact(source, size):
    data = bytearray()
    while len(data) < size:
        chunk = source.read(size - len(data))
        if not chunk:
            break
        data.extend(chunk)
    return data


def serve(source, sink):
    model = None
    while True:
        header = read_exact(source, 4)
        if not header:
            return
        size = int.from_bytes(header, "little")
        if len(header) != 4 or size > MAX_PAYLOAD:
            # Cannot resynchronise an unbounded or partial frame.
            sink.write(b"0")
            sink.flush()
            return
        payload = read_exact(source, size)
        try:
            if len(payload) != size or size < 4:
                raise ValueError("Invalid speech frame")
            voice, volume, rate = payload[:3]
            text = payload[3:].decode("utf-8")
            if model is None:
                model = load_model()
            for pcm in synthesize(model, text, voice, volume, rate):
                if volume:
                    play_pcm(pcm)
            result = b"1"
        except Exception:
            # Exceptions from phonemizers may include the original chat.
            result = b"0"
        sink.write(result)
        sink.flush()


if __name__ == "__main__":
    # Reserve the protocol pipe before loading native libraries that may print diagnostics.
    with os.fdopen(os.dup(sys.stdout.fileno()), "wb", buffering=0) as replies:
        with open(os.devnull, "wb") as null:
            os.dup2(null.fileno(), sys.stdout.fileno())
            os.dup2(null.fileno(), sys.stderr.fileno())
        logging.disable(logging.CRITICAL)
        os.environ["OPENBLAS_NUM_THREADS"] = "1"
        os.environ["OMP_NUM_THREADS"] = "2"
        serve(sys.stdin.buffer, replies)
