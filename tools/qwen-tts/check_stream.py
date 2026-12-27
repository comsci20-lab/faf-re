"""Offline GPU smoke test. Use the same three local paths as preview.py."""
import argparse
import time

import numpy as np
import torch

from fast_qwen import Voice


def run(voice, text, seed):
    chunks, arrivals = [], []

    def emit(chunk):
        arrivals.append(time.perf_counter() - start)
        chunks.append(chunk)

    torch.manual_seed(seed)
    torch.cuda.synchronize()
    start = time.perf_counter()
    voice.speak(text, emit)
    audio = np.concatenate(chunks)
    assert len(chunks) > 1
    assert all(len(c) == 6 * 1920 for c in chunks[:-1])
    assert 0 < len(chunks[-1]) <= 6 * 1920
    assert np.isfinite(audio).all() and 0.001 < np.max(np.abs(audio)) <= 1
    deadlines = arrivals[0] + np.arange(len(arrivals)) * 6 * 1920 / 24000
    print(f'First {arrivals[0]:.3f}s, total {arrivals[-1]:.3f}s, '
          f'audio {len(audio) / 24000:.3f}s, late by {max(arrivals - deadlines):.3f}s')
    return audio


if __name__ == '__main__':
    from pathlib import Path

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--model', required=True)
    parser.add_argument('--reference', required=True)
    parser.add_argument('--transcript', required=True, type=Path)
    args = parser.parse_args()
    torch.set_num_threads(4)
    voice = Voice(args.model, args.reference, args.transcript.read_text(encoding='utf-8-sig').strip())
    line = 'Can someone send some air support?'
    first = run(voice, line, 61)
    run(voice, 'The engineers are heading north. Where do you want the shields?', 62)
    # A different-length message must not leave tokens in the next request.
    repeated = run(voice, line, 61)
    np.testing.assert_allclose(first, repeated, atol=1e-4)
