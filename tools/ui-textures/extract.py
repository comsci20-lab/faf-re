"""Writes the design's controls (buttons, tabs, their icons) as SVG documents of their own, one per texture the game
asks for, for the engine to draw at the size each control has on the screen: svg/<faction>/<texture path>.svg under
the output folder (textures/ui/.../menu_btn_up.dds -> svg/uef/game/options_tab/menu_btn_up.svg). Each is the
design's own markup of that control (extract.html), so nothing of a neighbour comes with it.

Used by build.py; on its own, `python extract.py <out> [screen]` writes them for a look.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import render  # noqa: E402

FACTIONS = ['uef', 'cybran', 'aeon', 'seraphim']


# Bars, drawn by the design's bar() (extract.html SPECIAL): each fill on its back's rect, as the game lays the fill
# over the back; the health bars' yellow and red, which the game switches to as health drops, beside the green.
BARS = {
    '/game/resource-mini-bars/mini-energy-bar-back_bmp.dds': [64, 16, 125, 12],
    '/game/resource-bars/mini-mass-bar_bmp.dds': [64, 16, 125, 12],
    '/game/resource-bars/mini-energy-bar_bmp.dds': [64, 52, 125, 12],
    '/game/avatar/health-bar-back_bmp.dds': [1835, 307, 49, 13],
    '/game/avatar/health-bar-green.dds': [1835, 307, 49, 13],
    '/game/avatar/health-bar-yellow.dds': [1835, 307, 49, 13],
    '/game/avatar/health-bar-red.dds': [1835, 307, 49, 13],
    '/game/unit-build-over-panel/healthbar_bg.dds': [103, 819, 235, 20],
    '/game/unit-build-over-panel/healthbar_green.dds': [103, 819, 235, 20],
    '/game/unit-build-over-panel/healthbar_yellow.dds': [103, 819, 235, 20],
    '/game/unit-build-over-panel/healthbar_red.dds': [103, 819, 235, 20],
    '/game/unit-build-over-panel/shieldbar.dds': [103, 819, 235, 20],
    # the score panel's glyphs, on the design's 48-unit icon grid (kept in proportion: extract.html MEET)
    '/game/build-ui/icon-mass_bmp.dds': [0, 0, 48, 48],
    '/game/build-ui/icon-energy_bmp.dds': [0, 0, 48, 48],
    '/game/unit_view_icons/time.dds': [0, 0, 48, 48],
    '/widgets/faction-icons-alpha_bmp/observer_ico.dds': [0, 0, 48, 48],
    '/dialogs/score-overlay/tank_bmp.dds': [0, 0, 48, 48],
}


def controls(entries, is_control):
    """The job's controls: one per state texture of every control entry, and the bars."""
    out = [{'key': key, 'rect': rect, 'state': 'up', 'sel': False, 'part': 'all'} for key, rect in BARS.items()]
    for e in entries:
        if not is_control(e) or e['file'] in BARS:
            continue
        for spec, state in e['states'].items():
            sel = state.startswith('sel')
            out.append({'key': spec, 'rect': e['rect'], 'state': state[3:] if sel else state, 'sel': sel,
                        'part': e['part']})
    return out


def run(faction, screen, job_controls):
    """{texture spec: svg text or None} for one faction."""
    work = tempfile.mkdtemp(prefix='ui-extract-')
    try:
        spec = os.path.join(work, 'job.js')
        with open(spec, 'w', encoding='utf-8') as f:
            f.write('window.JOB = ' + json.dumps({'screen': screen, 'controls': job_controls}) + ';')
        url = 'file:///' + os.path.join(HERE, 'extract.html').replace('\\', '/') + '#%s/%s' % (
            faction, 'file:///' + spec.replace('\\', '/'))
        cmd = [render.chrome(), '--headless=new', '--disable-gpu', '--no-first-run', '--hide-scrollbars',
               '--user-data-dir=' + os.path.join(work, 'profile'), '--allow-file-access-from-files',
               '--window-size=1920,1080', '--virtual-time-budget=8000', '--dump-dom', url]
        r = subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', timeout=300)
        dom = r.stdout
        start = dom.find('<pre id="out">', dom.find('<body'))
        end = dom.find('</pre>', start)
        if start < 0 or end < 0:
            raise RuntimeError('the design page gave no controls:\n' + r.stderr[-2000:])
        import html
        return json.loads(html.unescape(dom[start + len('<pre id="out">'):end]))
    finally:
        shutil.rmtree(work, ignore_errors=True)


def write(out, screen, entries, is_control):
    job = controls(entries, is_control)
    written = missing = 0
    for faction in FACTIONS:
        docs = run(faction, screen, job)
        for key, svg in docs.items():
            if not svg:
                missing += 1
                continue
            path = os.path.join(out, 'svg', faction, os.path.splitext(key.lstrip('/'))[0] + '.svg')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(svg)
            written += 1
    print(screen, written, 'control drawings,', missing, 'with no button in the design')
    return written


if __name__ == '__main__':
    import build
    out = os.path.abspath(sys.argv[1])
    screen = sys.argv[2] if len(sys.argv) > 2 else 'hud'
    m = json.load(open(os.path.join(HERE, 'maps', screen + '.json'), encoding='utf-8'))
    write(out, screen, m['entries'], build.is_control)
