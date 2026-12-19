"""Makes the parts map (maps/<screen>.json) from a control dump of the running game.

The dump is what a capture of the game's interface logs for each control: its texture, its rectangle and whether it
is shown, taken at 1920x1080 and UI scale 1.25, where the design's coordinates (design/*.js) and the game's agree.
Each texture the remaster replaces becomes one entry: the file (relative to the skin's texture folder), the rectangle
it covers on that screen, its size in pixels (read from the game's own file, so a new one fits the same layout), the
sizes of skins whose own file has another size, and the files of its other states (over, down, disabled, selected).

python map_from_dump.py <dump.txt> <tag prefix, e.g. hud_uef> <screen> <game data folder>...
"""
import json
import os
import re
import struct
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))

# Folders (relative to a skin's texture folder) whose textures the remaster draws. Anything else the game shows keeps
# its own picture: unit icons, strategic icons, faction icons, the score's per-row icons, text and the minimap.
FOLDERS = {
    'hud': [
        '/game/resource-panel/', '/game/resource-bars/', '/game/resources/', '/game/resource-mini-bars/',
        '/game/bracket-left/', '/game/bracket-right/', '/game/bracket-left-energy/', '/game/bracket-right-energy/',
        '/game/filter-ping-panel/', '/game/filter-arrow_btn/', '/game/mfd_btn/',
        '/game/mini-map-brd/', '/game/mini-map-glow-brd/', '/game/drag-handle/', '/game/menu-btns/',
        '/game/options-panel/', '/game/options_tab/',
        '/game/score-panel/', '/game/avatar/', '/game/avatar-arrow_btn/',
        '/game/unit-build-over-panel/', '/game/filter-ping-list-panel/',
        '/game/orders-panel/', '/game/orders/',
        '/game/construct-panel/', '/game/construct-tab_btn/', '/game/construct-tech_btn/', '/game/construct-sm_btn/',
        '/game/c-q-e-panel/',
        '/game/tab-l-btn/', '/game/tab-r-btn/', '/game/tab-t-btn/',
        '/game/unit_view_icons/reclaim_alt_mass', '/game/unit_view_icons/reclaim_alt_energy',
        '/game/unit_view_icons/idle', '/game/unit_view_icons/build.dds',
    ],
}
# Textures drawn over a button of the same place (its icon): taken from the icons alone, and they take no pixels from
# the button under them.
ICON = [r'/construct-sm_btn/(infinite|pause|rewind|back|forward|fforward|template)_(on|off)\.dds$']
# Buttons with such an icon over them: drawn without the design's icon.
FACE = [r'/construct-sm_btn/(left|mid|right)_btn_']
# Left as the game draws them: glows and warnings whose look the design doesn't give.
KEEP = [r'/pause_btn/glow_bmp\.dds$', r'/resource-panel/alert-', r'/game/resources/.*_(over|down|dis)']

# A texture's state, from its file name, and the layer it is drawn from.
STATES = [
    (r'_btn_up_sel(_bmp)?\.dds$', 'sel'), (r'_btn_over_sel(_bmp)?\.dds$', 'selover'),
    (r'_btn_dis_sel(_bmp)?\.dds$', 'seldis'), (r'_btn_down_sel(_bmp)?\.dds$', 'seldown'),
    (r'_btn_selected(_bmp)?\.dds$', 'sel'), (r'_btn_sel(_bmp)?\.dds$', 'sel'),
    (r'_btn_up(_bmp)?\.dds$', 'up'), (r'_btn_over(_bmp)?\.dds$', 'over'),
    (r'_btn_down(_bmp)?\.dds$', 'down'), (r'_btn_dis(_bmp)?\.dds$', 'dis'),
    (r'_on\.dds$', 'sel'), (r'_off\.dds$', 'up'),
]
FAMILY = re.compile(r'(_btn_(up_sel|over_sel|dis_sel|down_sel|selected|sel|up|over|down|dis)(_bmp)?|_(on|off))\.dds$')


def state_of(name):
    for pattern, layer in STATES:
        if re.search(pattern, name):
            return layer
    return 'up'


def family(name):
    m = FAMILY.search(name)
    return name[:m.start()] if m else None


def open_archives(folders):
    files = {}
    for folder in folders:
        for archive in sorted(os.listdir(folder)):
            if not archive.lower().endswith(('.scd', '.nx2', '.nx5')):
                continue
            try:
                z = zipfile.ZipFile(os.path.join(folder, archive))
            except zipfile.BadZipFile:
                continue
            for n in z.namelist():
                if n.lower().startswith('textures/ui/'):
                    files['/' + n.lower()] = (z, n)
    return files


def dds_size(files, path):
    z, n = files[path]
    head = z.read(n)[:24]
    h, w = struct.unpack('<II', head[12:20])
    return [w, h]


def main():
    dump, prefix, screen = sys.argv[1:4]
    data = sys.argv[4:]
    if not data:
        sys.exit('usage: map_from_dump.py DUMP PREFIX SCREEN GAMEDATA_FOLDER... (the game\'s and FAF\'s gamedata folders)')
    files = open_archives(data)
    skin = prefix.split('_')[-1]
    entries = {}
    for line in open(dump, encoding='utf-8', errors='replace'):
        p = line.rstrip('\n').split('|')
        if len(p) < 10 or p[0] != prefix:
            continue
        hidden, l, t, w, h, alpha, tex = p[2], float(p[3]), float(p[4]), float(p[5]), float(p[6]), float(p[7]), p[8]
        tex = tex.lower()
        m = re.match(r'^/textures/ui/([a-z_]+)(/.+)$', tex)
        if not m or alpha <= 0 or w <= 0 or h <= 0:
            continue
        where, spec = m.group(1), m.group(2)
        if where not in (skin, 'common'):
            continue
        if not any(f in spec for f in FOLDERS[screen]):
            continue
        # The order buttons are reported hidden while they show (their parent's flag); every other hidden one is left.
        if hidden == '1' and '/game/orders/' not in spec:
            continue
        if any(re.search(k, spec) for k in KEEP):
            continue
        rect = [round(l), round(t), round(w), round(h)]
        key = (spec, tuple(rect))
        if key in entries:
            continue
        fam = family(spec)
        states = {}
        if fam:
            folder = '/textures/ui/' + where
            for path in files:
                if path.startswith(folder + fam) and family(path[len(folder):]) == fam:
                    states[path[len(folder):]] = state_of(path)
        else:
            states[spec] = 'up'
        # Skins whose own copy of a state's file has another size: the remastered copy for that skin gets it, so the
        # layout code, which sizes controls by their textures, places it as it places the original.
        sizes = {}
        if where == skin:
            for state_spec in states:
                own = {}
                for other in ('uef', 'cybran', 'aeon', 'seraphim'):
                    path = '/textures/ui/' + other + state_spec
                    if path in files:
                        own[other] = dds_size(files, path)
                if len({tuple(v) for v in own.values()}) > 1:
                    sizes[state_spec] = own
        entries[key] = {
            'file': spec,
            'skinned': where == skin,
            'rect': rect,
            'size': dds_size(files, '/textures/ui/' + where + spec),
            'part': 'icon' if any(re.search(i, spec) for i in ICON) else 'face' if any(
                re.search(i, spec) for i in FACE) else 'all',
            'states': dict(sorted(states.items())),
        }
        if sizes:
            entries[key]['sizes'] = dict(sorted(sizes.items()))
    out = os.path.join(HERE, 'maps', screen + '.json')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    ordered = sorted(entries.values(), key=lambda e: (e['rect'][2] * e['rect'][3], e['file']))
    with open(out, 'w', encoding='utf-8') as f:
        json.dump({'screen': screen, 'scale': 1.25, 'entries': ordered}, f, indent=1)
    print(out, len(ordered), 'entries,', sum(len(e['states']) for e in ordered), 'files')


if __name__ == '__main__':
    main()
