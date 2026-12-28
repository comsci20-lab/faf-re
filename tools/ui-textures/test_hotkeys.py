# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
"""Tests of what the pages leave out of the design's order buttons (hotkeys.js), with the scripts of each page run in
Node.js instead of Chrome.

    python -m unittest discover -s tools/ui-textures
"""

import json
import pathlib
import re
import shutil
import subprocess
import unittest

HERE = pathlib.Path(__file__).resolve().parent
# How many hotkey caps (kit.js key()) each panel's drawing holds, once its page's scripts have run. It says the design's
# own number too, so that a design without caps doesn't pass for one whose caps were taken off.
COUNT = r"""
const fs = require('fs'), vm = require('vm'), at = process.argv[2];
function caps(scripts) {
  const window = { IMG: new Proxy({}, { get: () => '' }), $: () => null, V: { scr: '' } };
  const page = vm.createContext({ window, IMG: window.IMG, $: window.$, V: window.V, console,
    matchMedia: () => ({ matches: true }), setInterval: () => 0 });
  for (const script of scripts) vm.runInContext(fs.readFileSync(at + '/' + script, 'utf8'), page, { filename: script });
  return JSON.parse(vm.runInContext(`T = Object.values(F)[0]; S.sel = new Set();
    JSON.stringify(Object.fromEntries(Object.entries({ orders, avatars }).map(([name, draw]) =>
      [name, draw().split('fill="#07090b" fill-opacity=".94"').length - 1])))`, page));
}
const scripts = JSON.parse(process.argv[3]);
console.log(JSON.stringify({ page: caps(scripts), design: caps(scripts.filter(name => name.startsWith('design/'))) }));
"""


@unittest.skipUnless(shutil.which('node'), 'runs the design in Node.js')
class Hotkeys(unittest.TestCase):
    def test_no_order_button_has_the_cap_of_a_key(self):
        for page in ('render.html', 'extract.html'):
            with self.subTest(page=page):
                scripts = re.findall(r'<script src="([^"]+)">', (HERE / page).read_text(encoding='utf-8'))
                counted = subprocess.run(
                    ['node', '-', str(HERE), json.dumps(scripts)],
                    input=COUNT,
                    capture_output=True,
                    text=True,
                    encoding='utf-8',
                    timeout=60,
                    check=False,
                )
                self.assertEqual(counted.returncode, 0, counted.stderr)
                caps = json.loads(counted.stdout)
                self.assertEqual(caps['design'], {'orders': 10, 'avatars': 2})
                # The avatars' caps hold a count, which the game draws there.
                self.assertEqual(caps['page'], {'orders': 0, 'avatars': 2})


if __name__ == '__main__':
    unittest.main()
