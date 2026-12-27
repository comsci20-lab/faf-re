"""Play or save local English voice previews. Never send text to a network service."""
import argparse
from contextlib import contextmanager
import os
from pathlib import Path
import subprocess
import sys
import time

import soundfile as sf
import torch

from fast_qwen import Voice


@contextmanager
def destination(output):
    if output:
        with sf.SoundFile(output, 'x', samplerate=24000, channels=1, subtype='PCM_16', format='WAV') as wav:
            yield wav.write
        return
    # Keep one audio device open between chunks. Low probe limits let ffplay
    # begin with the first block instead of waiting for the entire sentence.
    with subprocess.Popen(['ffplay', '-nodisp', '-autoexit', '-loglevel', 'error',
                           '-probesize', '32', '-analyzeduration', '1', '-f', 'f32le',
                           '-sample_rate', '24000', '-ch_layout', 'mono', '-i', 'pipe:0'],
                          stdin=subprocess.PIPE) as player:
        def play(block):
            player.stdin.write(block.astype('<f4', copy=False).tobytes())
            player.stdin.flush()

        try:
            yield play
        finally:
            player.stdin.close()
        if player.wait():
            raise RuntimeError('Audio playback failed. Check ffplay and the output device.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--model', required=True, type=Path, help='Local 12Hz 0.6B Base directory')
    parser.add_argument('--reference', required=True, type=Path, help='Authorised voice reference WAV')
    parser.add_argument('--transcript', required=True, type=Path, help='UTF-8 text of the reference')
    parser.add_argument('--output', type=Path, help='Write a new WAV instead of playing speech')
    parser.add_argument('text', nargs='*', help='Messages to read, or omit to read lines until EOF')
    args = parser.parse_args()
    os.environ['HF_HUB_OFFLINE'] = '1'
    torch.set_num_threads(4)
    if not torch.cuda.is_available() or not torch.cuda.is_bf16_supported():
        parser.error('This runner requires CUDA with BF16 support.')
    if args.output and args.output.exists():
        parser.error('Choose a new output filename.')
    voice = Voice(args.model, args.reference, args.transcript.read_text(encoding='utf-8-sig').strip())
    print('Ready. Enter one message per line. Ctrl+Z then Enter finishes on Windows.', file=sys.stderr)
    with destination(args.output) as send:
        for raw in args.text or sys.stdin:
            if not raw.strip():
                continue
            start = time.perf_counter()
            first = None
            samples = 0

            def emit(block):
                nonlocal first, samples
                if first is None:
                    first = time.perf_counter() - start
                samples += len(block)
                send(block)

            try:
                voice.speak(raw.strip(), emit)
            except ValueError as error:
                if args.text or args.output:
                    raise
                print(error, file=sys.stderr)
                continue
            if first is not None:
                print(f'First audio {first:.3f}s, delivered {samples / 24000:.2f}s of speech '
                      f'in {time.perf_counter() - start:.3f}s', file=sys.stderr)


if __name__ == '__main__':
    main()
