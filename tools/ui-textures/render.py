"""Renders parts of the design with headless Chrome (render.html) and hands back the pictures.

Used by build.py; on its own, `python render.py <faction> <screen> <out.png>` renders the screen's frame layer (no
text, no pictures, no buttons) for a look.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
CHROME_CANDIDATES = [
    os.environ.get('CHROME', ''),
    r'C:\Program Files\Google\Chrome\Application\chrome.exe',
    r'C:\Program Files (x86)\Google\Chrome\Application\chrome.exe',
    '/usr/bin/google-chrome', '/usr/bin/chromium', '/usr/bin/chromium-browser',
]


def chrome():
    for c in CHROME_CANDIDATES:
        if c and os.path.exists(c):
            return c
    found = shutil.which('chrome') or shutil.which('google-chrome') or shutil.which('chromium')
    if not found:
        raise SystemExit('Chrome not found; set CHROME to its path')
    return found


def render(faction, screen, cells, size, scale=2, frames=None):
    """Draws `cells` (layers, see render.html) for `faction` on a page of `size` CSS pixels; returns an RGBA picture
    at `scale` device pixels per CSS pixel. Cell positions and sizes are in CSS pixels. `frames` for screen 'frames'."""
    work = tempfile.mkdtemp(prefix='ui-textures-')
    try:
        spec = os.path.join(work, 'job.js')
        with open(spec, 'w', encoding='utf-8') as f:
            f.write('window.JOB = ' + json.dumps({'screen': screen, 'cells': cells, 'frames': frames or []}) + ';')
        out = os.path.join(work, 'shot.png')
        url = 'file:///' + os.path.join(HERE, 'render.html').replace('\\', '/') + '#%s/%s' % (
            faction, 'file:///' + spec.replace('\\', '/'))
        cmd = [chrome(), '--headless=new', '--disable-gpu', '--no-first-run', '--hide-scrollbars',
               '--user-data-dir=' + os.path.join(work, 'profile'), '--allow-file-access-from-files',
               '--force-device-scale-factor=%g' % scale, '--default-background-color=00000000',
               '--window-size=%d,%d' % size, '--virtual-time-budget=4000', '--screenshot=' + out, url]
        # a busy machine (a build linking beside it) can take Chrome past one wait: a second try before failing
        why = ''
        for attempt in range(2):
            try:
                r = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
                why = r.stdout + r.stderr
            except subprocess.TimeoutExpired:
                why = 'Chrome took longer than 300 s (try %d)' % (attempt + 1)
                continue
            if os.path.exists(out):
                break
        if not os.path.exists(out):
            raise RuntimeError('Chrome made no picture:\n' + why)
        return Image.open(out).convert('RGBA').copy()
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    fac, screen, path = sys.argv[1:4]
    img = render(fac, screen, [{'x': 0, 'y': 0, 'scale': 1, 'state': 'up', 'hide': ['[data-id]']}], (1920, 1080), scale=1)
    img.save(path)
    print(path, img.size)
