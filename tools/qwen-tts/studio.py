"""Offline DJ Voice Studio. Run with --model pointing to a local Qwen Base folder."""
import argparse
import json
import os
from pathlib import Path
import queue
import re
import subprocess as sp
import sys
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk

import numpy as np

from studio_audio import HIDDEN, RATE, Renderer, STYLES, export

CONFIG = Path(os.getenv('LOCALAPPDATA', Path.home())) / 'Microchip' / 'DJ Voice Studio' / 'voices.json'
BG, PANEL, INK, AQUA, MUTED = '#0b121d', '#141f2e', '#eff6ff', '#58e3c4', '#9db1c8'


class Studio:
    def __init__(self, root, model, script=None):
        self.root = root
        root.title('DJ Voice Studio')
        root.configure(bg=BG)
        root.minsize(880, 650)
        root.option_add('*Font', '{Segoe UI} 10')
        self.profiles = json.loads(CONFIG.read_text(encoding='utf8')) if CONFIG.exists() else {}
        self.jobs, self.events = queue.Queue(), queue.Queue()
        self.stop = threading.Event()
        self.player = None
        self.busy = False
        self.saved = ''
        self.renderer = Renderer(model)
        threading.Thread(target=self.worker, daemon=True).start()

        def label(parent, title, size=10, color=MUTED):
            return tk.Label(parent, text=title, bg=parent['bg'], fg=color,
                            font=('Segoe UI', size, 'bold'), anchor='w')

        def button(parent, title, action, primary=False):
            return tk.Button(parent, text=title, command=action, relief='flat', cursor='hand2',
                             bg=AQUA if primary else '#243449', fg=BG if primary else INK,
                             activebackground='#97f3df', activeforeground=BG, padx=9, pady=4, bd=0)

        header = tk.Frame(root, bg=BG)
        header.pack(fill='x', padx=22, pady=15)
        logo = tk.Canvas(header, width=40, height=36, bg=BG, highlightthickness=0)
        logo.pack(side='left')
        for x, h in enumerate((5, 12, 17, 9, 5)):
            logo.create_line(4+x*7, 18-h, 4+x*7, 18+h, fill=AQUA, width=4)
        label(header, 'DJ Voice Studio', 18, INK).pack(side='left', padx=10)
        label(header, 'QWEN3-TTS   /   LOCAL', 9, AQUA).pack(side='left')
        button(header, 'Save script', self.save).pack(side='right')
        button(header, 'Open script', self.open).pack(side='right', padx=8)

        transport = tk.Frame(root, bg=BG)
        transport.pack(side='bottom', fill='x', padx=22, pady=16)
        self.actions = []
        for title, fmt in [('▶   Preview', ''), ('Export MP3', '.mp3'), ('Export WAV', '.wav')]:
            b = button(transport, title, lambda f=fmt: self.start(f), not fmt)
            b.pack(side='right' if fmt else 'left', padx=4)
            self.actions.append(b)
        self.cancel = button(transport, '■   Stop', self.halt)
        self.cancel.pack(side='left', padx=5)
        self.cancel.config(state='disabled')
        self.status = label(transport, 'Ready   ·   Ctrl + Enter to preview')
        self.status.pack(side='left', padx=8)
        self.progress = ttk.Progressbar(root)
        self.progress.pack(side='bottom', fill='x', padx=22, pady=(12, 0))

        side = tk.Frame(root, bg=PANEL, padx=16, pady=13)
        side.pack(side='right', fill='y', padx=(12, 22))
        label(side, 'VOICE', color=AQUA).pack(fill='x')
        self.voice = ttk.Combobox(side, state='readonly', width=24, values=list(self.profiles))
        self.voice.pack(fill='x', pady=8)
        if self.profiles:
            self.voice.current(0)
        self.style = ttk.Combobox(side, state='readonly', values=['default', *STYLES], width=24)
        self.style.current(0)
        label(side, 'Reference for expression').pack(fill='x')
        self.style.pack(fill='x', pady=5)
        self.ref = label(side, '', 9)
        self.ref.pack(fill='x')
        for combo in [self.style, self.voice]:
            combo.bind('<<ComboboxSelected>>', self.reference)
        self.reference()
        button(side, 'Add voice / set reference', self.attach).pack(fill='x', pady=8)
        label(side, 'DELIVERY', color=AQUA).pack(fill='x', pady=(10, 2))
        self.controls = []
        for name, low, high, step, initial in [('Speed ×', .6, 1.5, .05, 1),
                                               ('Pitch • semitones', -5, 5, .1, 0),
                                               ('Volume • dB', -18, 6, .5, 0)]:
            slider = tk.Scale(side, label=name, from_=low, to=high, resolution=step,
                              orient='horizontal', bg=PANEL, fg=INK, troughcolor=BG,
                              activebackground=AQUA, bd=0, highlightthickness=0)
            slider.set(initial)
            slider.pack(fill='x', pady=3)
            self.controls.append(slider)
        button(side, 'Reset sliders', lambda: [s.set(x) for s, x in zip(self.controls, (1, 0, 0))]).pack(fill='x')

        main = tk.Frame(root, bg=PANEL, padx=15, pady=13)
        main.pack(fill='both', expand=True, padx=(22, 0))
        label(main, 'EXPRESSION    /    Select words or place the cursor', color=AQUA).pack(fill='x')
        for row in (list(STYLES)[:6], list(STYLES)[6:] + ['reset'],
                    ['pause=0.5', 'speed=1.2', 'pitch=+2', 'volume=-2']):
            bar = tk.Frame(main, bg=PANEL)
            bar.pack(fill='x', pady=(6, 0))
            for tag in row:
                button(bar, tag.capitalize(), lambda t=tag: self.insert(t)).pack(
                    side='left', fill='x', expand=True, padx=(0, 4))
        label(main, 'SCRIPT    /    Edit tag values directly in the text', 9).pack(fill='x', pady=(14, 6))
        self.text = tk.Text(main, width=40, height=8, wrap='word', bg=BG, fg=INK, insertbackground=AQUA,
                            font=('Segoe UI', 13), padx=14, pady=12, spacing2=4, spacing3=6,
                            selectbackground='#395681', undo=True, bd=0, exportselection=False)
        scroll = ttk.Scrollbar(main, command=self.text.yview)
        scroll.pack(side='right', fill='y')
        self.text.configure(yscrollcommand=scroll.set)
        self.text.pack(fill='both', expand=True)
        self.text.tag_configure('tag', foreground=AQUA)
        self.text.bind('<<Modified>>', self.color)
        self.text.focus_set()
        if script:
            self.load(Path(script))
        root.bind('<Control-Return>', lambda e: (self.start(''), 'break')[1])
        root.protocol('WM_DELETE_WINDOW', self.close)
        root.after(60, self.poll)

    def reference(self, event=None):
        selected = self.profiles.get(self.voice.get(), {})
        self.ref.config(text='Recording assigned' if self.style.get() in selected else 'Using delivery preset')

    def attach(self):
        style = self.style.get()
        name = self.voice.get()
        if style == 'default':
            name = simpledialog.askstring('New voice', 'Voice name')
            if not name or not name.strip():
                return
            name = name.strip()
        elif not name:
            return messagebox.showinfo('Voice', 'Add a default recording first.')
        if style in self.profiles.get(name, {}) and not messagebox.askyesno('Replace', f'Replace {name} / {style}?'):
            return
        path = filedialog.askopenfilename(filetypes=[('Reference audio', '*.wav')])
        if not path:
            return
        transcript = simpledialog.askstring('Reference', 'Enter the exact words spoken in this recording')
        if transcript and transcript.strip():
            profiles = dict(self.profiles)
            profiles[name] = {**profiles.get(name, {}), style: [path, transcript.strip()]}
            CONFIG.parent.mkdir(exist_ok=True, parents=True)
            tmp = CONFIG.with_suffix('.tmp')
            tmp.write_text(json.dumps(profiles, indent=2), encoding='utf8')
            tmp.replace(CONFIG)
            self.profiles = profiles
            self.voice.config(values=list(profiles))
            self.voice.set(name)
            self.reference()

    def insert(self, tag):
        t = self.text
        t.edit_separator()
        if t.tag_ranges('sel'):
            a, b = t.tag_ranges('sel')
            if not tag.startswith('pause') and tag != 'reset':
                t.insert(b, '[reset]')
            t.insert(a, f'[{tag}]')
            t.tag_remove('sel', '1.0', 'end')
        else:
            t.insert('insert', f'[{tag}]')
        t.edit_separator()
        t.focus_set()

    def color(self, event):
        if self.text.edit_modified():
            self.text.edit_modified(False)
            self.text.tag_remove('tag', '1.0', 'end')
            for match in re.finditer(r'\[[^\]\n]*\]', self.script()):
                self.text.tag_add('tag', f'1.0+{match.start()}c', f'1.0+{match.end()}c')

    def script(self):
        return self.text.get('1.0', 'end-1c')

    def load(self, path):
        self.saved = path.read_text(encoding='utf-8-sig')
        self.text.delete('1.0', 'end')
        self.text.insert('1.0', self.saved)
        self.text.edit_reset()

    def open(self):
        if self.saved != self.script() and not messagebox.askyesno('Open', 'Discard unsaved script changes?'):
            return
        path = filedialog.askopenfilename(filetypes=[('Script', '*.txt')])
        if path:
            self.load(Path(path))

    def save(self):
        path = filedialog.asksaveasfilename(defaultextension='.txt', filetypes=[('Script', '*.txt')])
        if path:
            Path(path).write_text(self.script(), encoding='utf8')
            self.saved = self.script()

    def start(self, fmt):
        if self.busy:
            return
        if not self.voice.get():
            return messagebox.showinfo('Voice', 'Add a voice recording first.')
        path = None
        if fmt:
            path = filedialog.asksaveasfilename(defaultextension=fmt, filetypes=[(fmt[1:].upper(), '*'+fmt)])
            if not path:
                return
            if Path(path).suffix.lower() != fmt:
                return messagebox.showerror('Export', f'Choose a {fmt} file.')
            if any(Path(path).resolve() == Path(r[0]).resolve() for p in self.profiles.values() for r in p.values()):
                return messagebox.showerror('Export', 'Choose a different name from the reference audio.')
        self.stop.clear()
        self.busy = True
        for button in self.actions:
            button.config(state='disabled')
        self.cancel.config(state='normal')
        self.progress['value'] = 0
        self.status.config(text='Preparing voice…')
        self.jobs.put((self.script(), self.profiles[self.voice.get()], [s.get() for s in self.controls], path))

    def halt(self):
        self.stop.set()
        if self.player and self.player.poll() is None:
            self.player.terminate()

    def close(self):
        if self.saved != self.script() and not messagebox.askyesno('Close', 'Discard unsaved script changes?'):
            return
        self.halt()
        self.root.destroy()

    def check(self):
        if self.stop.is_set():
            raise InterruptedError()

    def worker(self):
        while True:
            script, profile, controls, path = self.jobs.get()
            result, error = 'Stopped', None
            try:
                def progress(i, n):
                    self.events.put(('progress', f'Processing {i} / {n}', 100*(i-1)/n))

                chunks = self.renderer.render(script, profile, controls, self.check, progress)
                if path:
                    pcm = np.concatenate(list(chunks))
                    self.check()
                    export(path, pcm)
                    result = f'Saved   ·   {len(pcm)/RATE:.1f} s'
                else:
                    self.play(chunks)
                    self.check()
                    result = 'Preview complete'
            except Exception as exc:
                if not self.stop.is_set():
                    result, error = 'Unable to render', str(exc) or type(exc).__name__
            self.events.put(('done', result, error))

    def play(self, chunks):
        first = next(chunks)
        self.check()
        with sp.Popen(['ffplay', '-nodisp', '-autoexit', '-loglevel', 'error', '-probesize', '32',
                       '-analyzeduration', '1', '-f', 'f32le', '-sample_rate', str(RATE),
                       '-ch_layout', 'mono', '-i', 'pipe:0'], stdin=sp.PIPE, creationflags=HIDDEN) as player:
            self.player = player
            pending = queue.Queue()

            def feed():
                try:
                    while (chunk := pending.get()) is not None:
                        if self.stop.is_set():
                            break
                        player.stdin.write(chunk.astype('<f4').tobytes())
                        player.stdin.flush()
                except OSError:
                    pass
                finally:
                    try:
                        player.stdin.close()
                    except OSError:
                        pass

            feeder = threading.Thread(target=feed, daemon=True)
            feeder.start()
            try:
                pending.put(first)
                for chunk in chunks:
                    self.check()
                    pending.put(chunk)
                self.events.put(('progress', 'Playing…', 100))
            except Exception:
                player.terminate()
                raise
            finally:
                pending.put(None)
                feeder.join()
                code = player.wait()
                self.player = None
            if code:
                raise RuntimeError('Preview failed. Check the audio output device.')

    def poll(self):
        while not self.events.empty():
            kind, title, value = self.events.get()
            self.status.config(text=title)
            if kind == 'progress':
                self.progress['value'] = value
            else:
                self.busy = False
                self.progress['value'] = 0 if value or self.stop.is_set() else 100
                for button in self.actions:
                    button.config(state='normal')
                self.cancel.config(state='disabled')
                if value:
                    messagebox.showerror('DJ Voice Studio', value)
        self.root.after(60, self.poll)


if __name__ == '__main__':
    if sys.stdout is None:
        sys.stdout = sys.stderr = open(os.devnull, 'w')
    os.environ.update(HF_HUB_OFFLINE='1', TRANSFORMERS_OFFLINE='1', HF_HUB_DISABLE_TELEMETRY='1')
    parser = argparse.ArgumentParser()
    parser.add_argument('--model', required=True)
    parser.add_argument('script', nargs='?')
    args = parser.parse_args()
    window = tk.Tk()
    window.report_callback_exception = lambda kind, err, tb: messagebox.showerror('DJ Voice Studio', str(err))
    Studio(window, args.model, args.script)
    window.mainloop()
