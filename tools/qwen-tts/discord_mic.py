"""Send only explicitly submitted DJ speech to a Windows virtual cable."""
import argparse
from contextlib import ExitStack
import ctypes as c
from ctypes import wintypes as w
import json
import os
from pathlib import Path
import queue
import re
import sys
import threading
import time
import tkinter as tk
from tkinter import messagebox, ttk

import numpy as np

from ai_editor import Editor, MODES, STYLES
from studio import CONFIG, BG, PANEL, INK, AQUA, MUTED

mm = c.WinDLL('winmm')
user = c.WinDLL('user32')
user.GetForegroundWindow.restype = w.HWND
user.SetForegroundWindow.argtypes = [w.HWND]
user.GetAncestor.argtypes = [w.HWND, w.UINT]
user.GetAncestor.restype = w.HWND


class Caps(c.Structure):
    _fields_ = [('mid', w.WORD), ('pid', w.WORD), ('version', w.DWORD),
                ('name', w.WCHAR * 32), ('formats', w.DWORD), ('channels', w.WORD),
                ('reserved', w.WORD), ('support', w.DWORD)]


class Format(c.Structure):
    _pack_ = 1
    _fields_ = [('tag', w.WORD), ('channels', w.WORD), ('rate', w.DWORD),
                ('bytes', w.DWORD), ('align', w.WORD), ('bits', w.WORD), ('extra', w.WORD)]


class Header(c.Structure):
    _fields_ = [('data', c.c_void_p), ('length', w.DWORD), ('recorded', w.DWORD),
                ('user', c.c_size_t), ('flags', w.DWORD), ('loops', w.DWORD),
                ('next', c.c_void_p), ('reserved', c.c_size_t)]


def cable():
    # MME truncates endpoint names to 31 characters. Never use WAVE_MAPPER.
    devices = []
    for index in range(mm.waveOutGetNumDevs()):
        caps = Caps()
        if not mm.waveOutGetDevCapsW(index, c.byref(caps), c.sizeof(caps)):
            if caps.name.casefold().startswith('cable input (vb-audio'):
                devices.append(index)
    if len(devices) != 1:
        raise RuntimeError('Connect one VB-CABLE Input device, then click Retry.')
    return devices[0]


def checked(code):
    if code:
        error = c.create_unicode_buffer(256)
        mm.waveOutGetErrorTextW(code, error, len(error))
        raise RuntimeError(error.value or f'Audio error {code}')


def speaker_device():
    # DRVM_MAPPER_PREFERRED_GET resolves the current default playback endpoint.
    index, flags = w.UINT(), w.DWORD()
    checked(mm.waveOutMessage(c.c_void_p(0xffffffff), 0x2015, c.byref(index), c.byref(flags)))
    caps = Caps()
    checked(mm.waveOutGetDevCapsW(index.value, c.byref(caps), c.sizeof(caps)))
    if 'vb-audio' in caps.name.casefold() or index.value == cable():
        raise RuntimeError('Select headphones or speakers as your Windows default output.')
    return index.value


def speech_switch(parent, label):
    enabled = tk.BooleanVar(master=parent)
    tk.Checkbutton(parent, text=label, variable=enabled,
                   bg=BG, fg=INK, activebackground=BG, activeforeground=AQUA,
                   selectcolor=PANEL, font=('Segoe UI', 10), bd=0).pack(side='left', padx=(0, 8))
    return enabled


class CableStream:
    """Keep each submitted buffer alive until the driver returns it."""
    def __init__(self, cancelled, monitor=False):
        self.monitor = monitor
        self.handle = w.HANDLE()
        self.pending = []
        self.cancelled = cancelled

    def __enter__(self):
        fmt = Format(1, 1, 24000, 48000, 2, 16, 0)
        device = speaker_device() if self.monitor else cable()
        checked(mm.waveOutOpen(c.byref(self.handle), device, c.byref(fmt), 0, 0, 0))
        return self

    def wait(self, limit):
        while len(self.pending) >= limit:
            if self.cancelled.is_set():
                raise InterruptedError()
            header, pcm = self.pending[0]
            if header.flags & 1:  # WHDR_DONE
                checked(mm.waveOutUnprepareHeader(self.handle, c.byref(header), c.sizeof(header)))
                self.pending.pop(0)
            else:
                time.sleep(.01)

    def write(self, block):
        self.wait(3)
        if self.cancelled.is_set():
            raise InterruptedError()
        pcm = (np.clip(block, -1, 1) * 32767).astype('<i2')
        header = Header(pcm.ctypes.data, pcm.nbytes)
        checked(mm.waveOutPrepareHeader(self.handle, c.byref(header), c.sizeof(header)))
        self.pending.append((header, pcm))
        checked(mm.waveOutWrite(self.handle, c.byref(header), c.sizeof(header)))

    def __exit__(self, *exc):
        mm.waveOutReset(self.handle)
        for header, pcm in self.pending:
            mm.waveOutUnprepareHeader(self.handle, c.byref(header), c.sizeof(header))
        mm.waveOutClose(self.handle)


def hotkeys(events):
    # Register only these shortcuts. No keyboard, clipboard or game chat monitoring.
    for key in 'DX':
        if not user.RegisterHotKey(None, ord(key), 0x4003, ord(key)):
            events.put(('hotkey_error', key))
            return
    msg = w.MSG()
    while user.GetMessageW(c.byref(msg), None, 0, 0) > 0:
        if msg.message == 0x312:
            events.put(('open' if msg.wParam == ord('D') else 'stop', None))


def game_chat(events):
    """Accept one small local message per connection. Keep chat out of logs and files."""
    kernel = c.WinDLL('kernel32', use_last_error=True)
    kernel.CreateNamedPipeW.restype = w.HANDLE
    kernel.OpenProcess.restype = w.HANDLE
    # Inbound only, first instance, reject remote connections, message mode.
    pipe = kernel.CreateNamedPipeW(r'\\.\pipe\MicrochipDJMic.v1', 0x80001, 0xE,
                                   1, 0, 1024, 0, None)
    if pipe == w.HANDLE(-1).value:
        events.put(('pipe_error', 'Game chat unavailable. Close any other DJ Discord Mic instance.'))
        return
    handle = w.HANDLE(pipe)
    data = c.create_string_buffer(1024)
    size = w.DWORD()
    pid = w.DWORD()
    while True:
        if not kernel.ConnectNamedPipe(handle, None) and c.get_last_error() != 535:  # already connected
            kernel.DisconnectNamedPipe(handle)
            time.sleep(.02)
            continue
        try:
            if not kernel.GetNamedPipeClientProcessId(handle, c.byref(pid)):
                continue
            process = w.HANDLE(kernel.OpenProcess(0x1000, False, pid))
            if not process:
                continue
            try:
                path = c.create_unicode_buffer(32768)
                length = w.DWORD(len(path))
                if not kernel.QueryFullProcessImageNameW(process, 0, path, c.byref(length)):
                    continue
                if Path(path.value).name.lower() not in ('main_x64.exe', 'main.exe'):
                    continue
            finally:
                kernel.CloseHandle(process)
            if kernel.ReadFile(handle, data, len(data), c.byref(size), None):
                line = data.raw[:size.value].decode('utf8', errors='replace').strip()
                if line:
                    prefix = '\x01DJM\x01'
                    events.put(('chat', (line.removeprefix(prefix), line.startswith(prefix))))
        finally:
            kernel.DisconnectNamedPipe(handle)


def speech_parts(text):
    # Bound Qwen's frame cache without making it pronounce word fragments.
    words = text.split()
    if any(len(word) > 220 for word in words):
        raise ValueError('Shorten words or links longer than 220 characters before speaking.')
    if len(words) <= 40 and len(' '.join(words)) <= 220:
        if words:
            yield ' '.join(words)
        return
    paragraphs = re.split(r'\n\s*\n', text.strip())
    if len(paragraphs) > 1:
        for paragraph in paragraphs:
            yield from speech_parts(paragraph)
        return
    while words:
        end = min(len(words), 40)
        while len(' '.join(words[:end])) > 220:
            end -= 1
        if end < len(words):
            for marks in ('.!?…', ',;:'):
                boundary = next((i for i in range(end, 0, -1)
                                 if words[i - 1].rstrip('''"')]}”’''').endswith(tuple(marks))), None)
                if boundary:
                    end = boundary
                    break
        yield ' '.join(words[:end])
        words = words[end:]


class SpeechSession:
    def __init__(self, root, model):
        self.root = root
        self.model = model
        self.events = queue.Queue()
        self.jobs = queue.Queue(maxsize=1)
        self.cancel = threading.Event()
        self.backlog = []
        self.editor = Editor(model)
        self.review = None

    def speech_options(self):
        panel = tk.Frame(self.root, bg=BG)
        panel.pack(fill='x', pady=4)
        self.monitor = speech_switch(panel, 'Hear my voice on this PC')
        self.preview = speech_switch(panel, 'Preview before speaking')
        row = tk.Frame(self.root, bg=BG)
        row.pack(fill='x', pady=(0, 8))
        tk.Label(row, text='Editing', bg=BG, fg=INK, font=('Segoe UI', 10)).pack(side='left')
        self.mode = ttk.Combobox(row, values=MODES, width=17, state='readonly', font=('Segoe UI', 10))
        self.mode.current(0)
        self.mode.pack(side='left', padx=8)
        self.australian = speech_switch(row, 'Australian English')
        self.australian.set(True)
        self.mode.bind('<<ComboboxSelected>>', self.warm_editor)

    def warm_editor(self, event):
        if self.mode.get() in STYLES:
            try:
                self.editor.start()
            except OSError:
                self.status.config(text='AI runtime missing. Using Basic.')

    def options(self):
        return self.mode.get(), self.australian.get(), self.preview.get()

    def review_text(self, request):
        original, edited, notice, reply = request
        if self.cancel.is_set():
            return
        dialog = self.review = tk.Toplevel(self.root)
        dialog.title('Review speech')
        dialog.configure(bg=BG, padx=16, pady=14)
        dialog.attributes('-topmost', True)
        tk.Label(dialog, text=notice or 'Edit the text below before speaking', bg=BG, fg=AQUA,
                 font=('Segoe UI', 11, 'bold')).pack(anchor='w')
        if original != edited:
            source = tk.Text(dialog, width=62, height=3, wrap='word', font=('Segoe UI', 10),
                             bg=BG, fg=MUTED, bd=0)
            source.insert('1.0', original)
            source.config(state='disabled')
            source.pack(fill='x', pady=5)
        draft = tk.Text(dialog, width=51, height=6, wrap='word', font=('Segoe UI', 12),
                        bg=PANEL, fg=INK, insertbackground=AQUA, padx=10, pady=8, undo=True)
        draft.pack(fill='both', expand=True, pady=10)
        draft.insert('1.0', edited)
        draft.focus_force()

        def finish(value):
            self.review = None
            dialog.destroy()
            reply.put(value)
            return 'break'

        def accept(event=None):
            return finish(draft.get('1.0', 'end-1c').strip())

        dialog.protocol('WM_DELETE_WINDOW', lambda: finish(''))
        dialog.bind('<Escape>', lambda event: finish(''))
        draft.bind('<Control-Return>', accept)
        for label, action in [('Speak  (Ctrl+Enter)', accept), ('Use original', lambda: finish(original)),
                              ('Skip', lambda: finish(''))]:
            tk.Button(dialog, text=label, command=action, bg=AQUA if action == accept else PANEL,
                      fg=BG if action == accept else INK, padx=12, pady=6, bd=0).pack(side='left', padx=4)

    def stop(self):
        self.backlog.clear()
        self.cancel.set()
        if self.review:
            self.review.destroy()
            self.review = None

    def quit(self):
        self.stop()
        self.editor.close()
        self.root.destroy()

    def worker(self):
        voice = None
        while True:
            job = self.jobs.get()
            notice = ''
            try:
                if job is None:
                    with CableStream(self.cancel):
                        pass
                    if voice is None:
                        self.events.put(('loading', 'Loading DJ v2 on the GPUâ€¦'))
                        path, transcript = json.loads(CONFIG.read_text(encoding='utf8'))['DJ v2']['default']
                        import torch
                        from fast_qwen import Voice
                        torch.set_num_threads(4)
                        voice = Voice(self.model, path, transcript)
                else:
                    original, monitor, (mode, australian, preview) = job
                    if mode in STYLES:
                        self.events.put(('loading', f'{mode}  •  Editing locally…'))
                    line, notice = self.editor.edit(original, mode, australian, self.cancel)
                    if self.cancel.is_set():
                        raise InterruptedError()
                    if preview:
                        reply = queue.Queue()
                        self.events.put(('review', (original, line, notice, reply)))
                        while not self.cancel.is_set():
                            try:
                                line = reply.get(timeout=.1)
                                break
                            except queue.Empty:
                                pass
                        if not line or self.cancel.is_set():
                            raise InterruptedError()
                    self.events.put(('loading', notice or 'Speaking to VB-CABLE…'))
                    with ExitStack() as stack:
                        stream = stack.enter_context(CableStream(self.cancel))
                        speakers = None
                        if monitor:
                            try:
                                speakers = stack.enter_context(CableStream(self.cancel, monitor=True))
                            except RuntimeError as exc:
                                notice = f'Mic only. {exc}'

                        def play(block):
                            nonlocal speakers, notice
                            stream.write(block)
                            if speakers is not None:
                                try:
                                    speakers.write(block)
                                except RuntimeError as exc:
                                    notice = f'Mic only. {exc}'
                                    speakers = None

                        # One natural take. No expression parser or pitch/tempo changes.
                        torch.manual_seed(124)
                        for part in speech_parts(line):
                            if self.cancel.is_set():
                                raise InterruptedError()
                            voice.speak(part, play)
                        stream.wait(1)
                        if speakers is not None:
                            speakers.wait(1)
            except InterruptedError:
                pass
            except Exception as exc:
                self.events.put(('error', str(exc)[:300] or type(exc).__name__))
                continue
            self.events.put(('ready', notice or 'Ready  â€¢  Discord input: CABLE Output (VB-Audio Virtual Cable)'))


class Mic(SpeechSession):
    def __init__(self, root, model):
        super().__init__(root, model)
        self.listening = False
        self.previous = None
        self.ready = False
        self.busy = True
        self.keys = True
        root.title('DJ Discord Mic')
        root.configure(bg=BG, padx=18, pady=14)
        root.resizable(False, False)
        root.attributes('-topmost', True)
        tk.Label(root, text='DJ v2    /    DISCORD MIC', bg=BG, fg=AQUA,
                 font=('Segoe UI', 11, 'bold')).pack(anchor='w')
        self.status = tk.Label(root, text='Checking VB-CABLEâ€¦', fg=INK, bg=BG, wraplength=500,
                               font=('Segoe UI', 10), justify='left')
        self.status.pack(anchor='w', pady=6)
        self.entry = tk.Entry(root, width=45, font=('Segoe UI', 14), bg=PANEL, fg=INK,
                              insertbackground=AQUA, relief='flat')
        self.entry.pack(fill='x', ipady=8)
        self.entry.bind('<Return>', self.send)
        root.bind('<Escape>', self.hide)
        self.speech_options()
        self.hint = tk.Label(root, text='Ctrl+Alt+D  Type     â€¢     Enter  Speak     â€¢     Ctrl+Alt+X  Stop',
                             bg=BG, fg=MUTED, font=('Segoe UI', 10))
        self.hint.pack(anchor='w', pady=8)
        bar = tk.Frame(root, bg=BG)
        bar.pack(fill='x')
        for label, fn in [('Speak', self.send), ('Stop', self.stop), ('Retry', self.retry),
                          ('Hide', self.hide), ('Quit', self.quit)]:
            tk.Button(bar, text=label, command=fn, bg=AQUA if label == 'Speak' else PANEL,
                      fg=BG if label == 'Speak' else INK, bd=0, padx=15, pady=5,
                      font=('Segoe UI', 10)).pack(side='left', padx=(0, 6))
        root.protocol('WM_DELETE_WINDOW', self.quit)
        root.update_idletasks()
        root.geometry(f'+{max(0,(root.winfo_screenwidth()-root.winfo_reqwidth())//2)}+100')
        self.hwnd = user.GetAncestor(root.winfo_id(), 2)
        threading.Thread(target=hotkeys, args=(self.events,), daemon=True).start()
        threading.Thread(target=self.worker, daemon=True).start()
        self.jobs.put(None)
        root.after(40, self.poll)

    def show(self):
        current = user.GetForegroundWindow()
        if current != self.hwnd:
            self.previous = current
        self.root.deiconify()
        self.root.lift()
        user.SetForegroundWindow(self.hwnd)
        self.entry.focus_force()

    def hide(self, event=None):
        self.entry.delete(0, 'end')
        if self.keys:
            self.root.withdraw()
        else:
            self.root.iconify()
        if self.previous:
            user.SetForegroundWindow(self.previous)
            self.previous = None

    def retry(self):
        if not self.busy:
            self.status.config(text="Checking VB-CABLEâ€¦")
            self.ready = False
            self.busy = True
            self.jobs.put_nowait(None)

    def send(self, event=None):
        line = self.entry.get().strip()
        if not self.ready or self.busy or not line:
            return
        if len(line) > 220 or len(line.split()) > 40:
            self.status.config(text='Use up to 220 characters and 40 words at a time.')
            return
        self.submit((line, self.monitor.get(), self.options()))
        self.hide()

    def submit(self, job):
        self.busy = True
        self.cancel.clear()
        self.status.config(text='Speaking to VB-CABLEâ€¦')
        self.jobs.put_nowait(job)

    def poll(self):
        while not self.events.empty():
            kind, text = self.events.get()
            if kind == 'open':
                self.show()
            elif kind == 'stop':
                self.stop()
            elif kind == 'pipe_error':
                self.hint.config(text=text)
            elif kind == 'chat':
                text = (*text, self.options())
                if self.ready and not self.busy:
                    self.submit(text)
                elif self.ready and len(self.backlog) < 4:
                    self.backlog.append(text)
            elif kind == 'hotkey_error':
                self.keys = False
                self.hint.config(text=f'Ctrl+Alt+{text} unavailable. Use the buttons or close the other instance.')
            elif kind == 'review':
                self.review_text(text)
            elif kind == 'loading':
                self.status.config(text=text)
            else:
                self.busy = False
                self.ready = kind == 'ready'
                self.status.config(text=text)
                if not self.ready:
                    self.backlog.clear()
                    self.show()
                elif not self.listening:
                    self.listening = True
                    threading.Thread(target=game_chat, args=(self.events,), daemon=True).start()
                elif self.backlog:
                    self.submit(self.backlog.pop(0))
        self.root.after(40, self.poll)

def launch(app, title):
    if sys.stdout is None:
        sys.stdout = sys.stderr = open(os.devnull, 'w')
    os.environ.update(HF_HUB_OFFLINE='1', TRANSFORMERS_OFFLINE='1', HF_HUB_DISABLE_TELEMETRY='1')
    parser = argparse.ArgumentParser()
    parser.add_argument('--model', required=True)
    args = parser.parse_args()
    window = tk.Tk()
    window.report_callback_exception = lambda kind, err, tb: messagebox.showerror(title, str(err))
    app(window, args.model)
    window.mainloop()


if __name__ == '__main__':
    launch(Mic, 'DJ Discord Mic')
