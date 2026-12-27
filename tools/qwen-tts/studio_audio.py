"""Local expression tags for the optimised Qwen Base runner."""
import os
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
from tempfile import NamedTemporaryFile

import numpy as np

RATE = 24000
HIDDEN = getattr(sp, 'CREATE_NO_WINDOW', 0)
# Tempo multiplier, pitch in semitones and gain in dB.
STYLES = {
    'warm': (.96, -.3, -.5), 'happy': (1.04, .8, 1), 'cheerful': (1.05, 1, 1),
    'grateful': (.94, -.2, 0), 'excited': (1.12, 1.2, 2), 'sad': (.87, -1, -2),
    'angry': (1.08, -.5, 3), 'sarcastic': (.92, .6, 0), 'urgent': (1.16, .4, 2),
    'soft': (.93, -.5, -3), 'emphasis': (.94, .5, 2),
}
LIMITS = {'speed': (.6, 1.5), 'pitch': (-5, 5), 'volume': (-18, 6), 'pause': (0, 10)}


def parse(script):
    style = 'default'
    settings = {}
    for part in re.split(r'(\[[^\[\]]*\])', script):
        if re.fullmatch(r'\[[^\[\]]*\]', part):
            key, _, value = part[1:-1].lower().partition('=')
            if part.lower() == '[reset]':
                style, settings = 'default', {}
            elif part[1:-1].lower() in STYLES:
                style, settings = key, {}
            elif key in LIMITS:
                low, high = LIMITS[key]
                if not re.fullmatch(r'[+-]?(?:\d+\.?\d*|\.\d+)', value) or not low <= float(value) <= high:
                    raise ValueError(f'Use {key} between {low} and {high}')
                if key == 'pause':
                    yield float(value)
                else:
                    settings[key] = float(value)
            else:
                raise ValueError(f'Unknown tag {part}')
        elif '[' in part or ']' in part:
            raise ValueError('Check the brackets around your tags')
        else:
            speed, pitch, gain = STYLES.get(style, (1, 0, 0))
            for sentence in re.split(r'\n+|(?<=[.!?])\s+', part.strip()):
                words = sentence.split()
                while words:
                    n = min(32, len(words))
                    while n > 1 and len(' '.join(words[:n])) > 220:
                        n -= 1
                    phrase = ' '.join(words[:n])
                    if len(phrase) > 220:
                        raise ValueError('Please break up the long word in your script')
                    words = words[n:]
                    if style in ('happy', 'cheerful', 'excited', 'urgent') and phrase[-1] not in '.,!?':
                        phrase += '!'
                    yield (phrase, style, settings.get('speed', speed),
                           settings.get('pitch', pitch), settings.get('volume', gain))


def ffmpeg(pcm, *args):
    result = sp.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(RATE),
                     '-ac', '1', '-i', '-', *args], input=pcm.astype('<f4').tobytes(),
                    capture_output=True, creationflags=HIDDEN)
    if result.returncode:
        raise RuntimeError(result.stderr.decode(errors='replace')[:500])
    return result.stdout


def adjust(pcm, speed, pitch, gain):
    if speed != 1 or pitch:
        effect = f'rubberband=tempo={speed}:pitch={2**(pitch/12)}:formant=preserved'
        pcm = np.frombuffer(ffmpeg(pcm, '-af', effect, '-f', 'f32le', '-'), '<f4')
    if not len(pcm):
        raise ValueError('Empty speech output')
    out = pcm * min(10**(gain/20), .99 / max(.001, float(np.max(np.abs(pcm)))))
    ramp = np.linspace(0, 1, min(120, len(out)//2))
    if len(ramp):
        out[:len(ramp)] *= ramp
        out[-len(ramp):] *= ramp[::-1]
    return out


def export(path, pcm):
    path = Path(path)
    codec = {'.mp3': ['-c:a', 'libmp3lame', '-b:a', '128k'],
             '.wav': ['-c:a', 'pcm_s16le']}[path.suffix.lower()]
    with NamedTemporaryFile(dir=path.parent, suffix=path.suffix, delete=False) as tmp:
        dest = Path(tmp.name)
    try:
        ffmpeg(pcm, *codec, str(dest))
        os.replace(dest, path)
    finally:
        dest.unlink(missing_ok=True)


class Renderer:
    """Used on one worker thread so CUDA state stays on the same thread."""
    def __init__(self, model):
        self.model = model
        self.voice = None

    @lru_cache(maxsize=8)
    def prompt(self, path, transcript, stamp):
        if self.voice is None:
            import torch
            from fast_qwen import Voice
            torch.set_num_threads(4)
            self.voice = Voice(self.model, path, transcript)
            return self.voice.prompt
        return self.voice.prepare_prompt(path, transcript)

    @lru_cache(maxsize=48)
    def speech(self, reference, phrase):
        prompt = self.prompt(*reference)
        self.voice.prompt = prompt
        blocks = []

        def emit(block):
            self.check()
            blocks.append(block)

        self.voice.speak(phrase, emit)
        return np.concatenate(blocks)

    def render(self, script, profile, controls, check, progress):
        self.check = check
        parts = list(parse(script))
        if not any(isinstance(p, tuple) for p in parts):
            raise ValueError('Enter some text to speak')
        for i, part in enumerate(parts):
            check()
            progress(i + 1, len(parts))
            if isinstance(part, float):
                yield np.zeros(round(RATE * part), dtype='f4')
                continue
            phrase, style, speed, pitch, gain = part
            path, transcript = profile.get(style, profile['default'])
            pcm = self.speech((path, transcript, Path(path).stat().st_mtime_ns), phrase)
            check()
            yield adjust(pcm, speed * controls[0], pitch + controls[1], gain + controls[2])
