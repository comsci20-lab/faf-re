"""Local-only chat dictation. No audio files or transcript logging."""
import ctypes
from collections import deque
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import queue
import re
import sys
import threading
import time

import numpy as np
import sounddevice as sd
from pywhispercpp.model import Model


def recognizer():
    path = Path(__file__).with_name("ggml-base.en.bin")
    if not path.is_file():
        raise FileNotFoundError(path)
    return Model(str(path), context_params={"use_gpu": False}, n_threads=2,
                 initial_prompt="Team chat. We need air support, mass and energy. Reply. All chat.",
                 language="en", no_context=True, single_segment=True, temperature=0.0,
                 print_realtime=False, print_progress=False, print_timestamps=False)


def decode(model, blocks, rate):
    samples = np.concatenate(blocks)
    if rate != 16000:
        samples = np.interp(np.arange(0, len(samples), rate / 16000),
                            np.arange(len(samples)), samples).astype(np.float32)
    if len(samples) < 4800 or np.max(np.abs(samples)) < 0.012:
        return "", False
    segments = model.transcribe(np.pad(samples, (3200, 16000)), extract_probability=True)
    text = " ".join(s.text.strip() for s in segments).strip()
    text = " ".join(text.split())
    if not text or len(text.encode()) > 220 or re.fullmatch(r"[\[(].*[\])]", text):
        return "", False
    return text, all(s.probability >= 0.82 for s in segments)


def wake_command(text, word):
    match = re.match(re.escape(word) + r"\b[\s,.:!?-]+(.+)", text, re.I)
    return match.group(1) if match else ""


def emit(message):
    sys.stdout.buffer.write(message.encode("utf-8") + b"\n")
    sys.stdout.buffer.flush()


def inputs(events):
    while True:
        cmd = sys.stdin.buffer.read(1)
        events.put((time.monotonic(), cmd))
        if not cmd:
            return


def focused(pid):
    user = ctypes.windll.user32
    user.GetForegroundWindow.restype = ctypes.c_void_p
    owner = ctypes.c_ulong()
    user.GetWindowThreadProcessId(ctypes.c_void_p(user.GetForegroundWindow()), ctypes.byref(owner))
    return owner.value == pid


def run(pid, options):
    mode, key, device, word = options.split(",")
    if mode not in ("1", "2", "3") or not re.fullmatch("[a-z]{2,20}", word):
        raise ValueError("Invalid mode")
    vk = (5, 6, 0x77, 0x78, 0x79, 0xA3)[int(key)-1]
    device = None if device == "" else int(device)
    model = recognizer()
    rate = int(sd.query_devices(device, "input")["default_samplerate"])
    events = queue.SimpleQueue()
    audio = queue.Queue(maxsize=60)
    threading.Thread(target=inputs, args=(events,), daemon=True).start()
    pool = ThreadPoolExecutor(max_workers=1)

    def capture(data, frames, timing, status):
        if not audio.full():
            audio.put_nowait(data[:, 0].copy())

    stream = None
    blocks = []
    pre = deque(maxlen=6)
    current = future = None
    generation = silent = voiced = 0
    last = time.monotonic()
    mute_until = 0
    held = active = False
    emit("ready")
    try:
        while True:
            now = time.monotonic()
            cmd = None
            try:
                last, cmd = events.get(timeout=0.015)
                if not cmd:
                    break
                emit("+")
                if cmd == b"b":
                    mute_until = now + 0.45
            except queue.Empty:
                pass
            now = time.monotonic()
            if now - last > 2:
                break
            allowed = focused(pid)
            down = allowed and mode == "1" and bool(ctypes.windll.user32.GetAsyncKeyState(vk) & 0x8000)
            start = down and not held
            held = down
            if cmd == b"c" or not allowed:
                if active or cmd == b"c":
                    generation += 1
                    emit("cancelled" if allowed else "blur")
                current = None
                blocks.clear()
                pre.clear()
            if current == "wake" and now < mute_until:
                generation += 1
                current = None
                blocks.clear()
                pre.clear()
                emit("idle")
            active = allowed
            if allowed and (start or cmd == b"r") and not (future and future[1]):
                generation += 1
                current = "hold" if start else "popup"
                blocks.clear()
                pre.clear()
                silent = voiced = 0
                emit("begin")
            listen = allowed and (current in ("popup", "hold") or
                                  (mode == "2" and now >= mute_until and not (future and future[1])))
            if listen and stream is None:
                stream = sd.InputStream(device=device, samplerate=rate, channels=1, dtype="float32",
                                        callback=capture, blocksize=rate // 20)
                stream.start()
            if not listen and stream is not None:
                stream.close()
                stream = None
                pre.clear()
                while not audio.empty():
                    audio.get_nowait()
            while not audio.empty():
                data = audio.get_nowait()
                power = float(np.mean(data * data))
                loud = power > 0.00004
                if current is None:
                    pre.append(data)
                    if not loud or mode != "2":
                        continue
                    current = "wake"
                    blocks.extend(pre)
                    pre.clear()
                    silent = voiced = 0
                    emit("wake")
                else:
                    blocks.append(data)
                silent = 0 if loud else silent + 1
                voiced += int(loud)
                if current in ("hold", "popup") and len(blocks) % 6 == 1:
                    emit("level " + str(min(100, int(power ** 0.5 * 800))))
            if current:
                if stream and not stream.active:
                    raise RuntimeError("Microphone disconnected")
                finished = (cmd == b"f" or (current == "hold" and not down) or
                            (current != "hold" and silent >= 15 and voiced > 2) or
                            (current == "wake" and silent >= 18) or len(blocks) >= 300)
                if finished or (not future and len(blocks) >= 32 and len(blocks) % 28 == 4 and current != "wake"):
                    if finished and current != "wake":
                        emit("processing")
                    future = (pool.submit(decode, model, list(blocks), rate), finished, generation, current)
                    if finished:
                        current = None
                        blocks.clear()
            if future and future[0].done():
                task, final, token, source = future
                future = None
                if token != generation or not allowed:
                    continue
                text, confident = task.result()
                if source == "wake":
                    text = wake_command(text, word) if time.monotonic() >= mute_until else ""
                    if not text:
                        emit("idle")
                        continue
                if final:
                    emit(("final " if confident else "review ") + text if text else "empty")
                elif text:
                    emit("partial " + text)
    finally:
        if stream:
            stream.close()
        pool.shutdown(cancel_futures=True)


if __name__ == "__main__":
    try:
        run(int(sys.argv[1]), sys.argv[2])
    except Exception:
        emit("error Check microphone access, input ID and local Whisper installation")
        time.sleep(1)
