"""Send only explicitly submitted DJ speech to a Windows virtual cable."""
import argparse
import ctypes as c
from ctypes import wintypes as w
import json
import os
from pathlib import Path
import queue
import sys
import threading
import time
import tkinter as tk
from tkinter import messagebox

import numpy as np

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


class CableStream:
    """Keep each submitted buffer alive until the driver returns it."""
    def __init__(self, cancelled):
        self.handle = w.HANDLE()
        self.pending = []
        self.cancelled = cancelled

    def __enter__(self):
        fmt = Format(1, 1, 24000, 48000, 2, 16, 0)
        checked(mm.waveOutOpen(c.byref(self.handle), cable(), c.byref(fmt), 0, 0, 0))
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
                    events.put(('chat', line))
        finally:
            kernel.DisconnectNamedPipe(handle)


class Mic:
    def __init__(self, root, model):
        self.root = root
        self.model = model
        self.events = queue.Queue()
        self.jobs = queue.Queue(maxsize=1)
        self.cancel = threading.Event()
        self.backlog = []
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
        self.status = tk.Label(root, text='Checking VB-CABLE…', fg=INK, bg=BG, wraplength=500,
                               font=('Segoe UI', 10), justify='left')
        self.status.pack(anchor='w', pady=6)
        self.entry = tk.Entry(root, width=45, font=('Segoe UI', 14), bg=PANEL, fg=INK,
                              insertbackground=AQUA, relief='flat')
        self.entry.pack(fill='x', ipady=8)
        self.entry.bind('<Return>', self.send)
        root.bind('<Escape>', self.hide)
        self.hint = tk.Label(root, text='Ctrl+Alt+D  Type     •     Enter  Speak     •     Ctrl+Alt+X  Stop',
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
            self.status.config(text="Checking VB-CABLE…")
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
        self.submit(line)
        self.hide()

    def submit(self, line):
        self.busy = True
        self.cancel.clear()
        self.status.config(text='Speaking to VB-CABLE…')
        self.jobs.put_nowait(line)

    def stop(self):
        self.backlog.clear()
        self.cancel.set()

    def quit(self):
        self.stop()
        self.root.destroy()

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
                if self.ready and not self.busy:
                    self.submit(text)
                elif self.ready and len(self.backlog) < 4:
                    self.backlog.append(text)
            elif kind == 'hotkey_error':
                self.keys = False
                self.hint.config(text=f'Ctrl+Alt+{text} unavailable. Use the buttons or close the other instance.')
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

    def worker(self):
        voice = None
        while True:
            line = self.jobs.get()
            try:
                if line is None:
                    with CableStream(self.cancel):
                        pass
                    if voice is None:
                        self.events.put(('loading', 'Loading DJ v2 on the GPU…'))
                        path, transcript = json.loads(CONFIG.read_text(encoding='utf8'))['DJ v2']['default']
                        import torch
                        from fast_qwen import Voice
                        torch.set_num_threads(4)
                        voice = Voice(self.model, path, transcript)
                else:
                    with CableStream(self.cancel) as stream:
                        # One natural take. No expression parser or pitch/tempo changes.
                        torch.manual_seed(124)
                        # Bound generated frames for long game messages without changing normal takes.
                        while line:
                            part = ' '.join(line.split()[:40])[:220]
                            voice.speak(part, stream.write)
                            line = ' '.join(line.split())[len(part):].strip()
                        stream.wait(1)
            except InterruptedError:
                pass
            except Exception as exc:
                self.events.put(('error', str(exc)[:300] or type(exc).__name__))
                continue
            self.events.put(('ready', 'Ready  •  Discord input: CABLE Output (VB-Audio Virtual Cable)'))


if __name__ == '__main__':
    if sys.stdout is None:
        sys.stdout = sys.stderr = open(os.devnull, 'w')
    os.environ.update(HF_HUB_OFFLINE='1', TRANSFORMERS_OFFLINE='1', HF_HUB_DISABLE_TELEMETRY='1')
    parser = argparse.ArgumentParser()
    parser.add_argument('--model', required=True)
    args = parser.parse_args()
    window = tk.Tk()
    window.report_callback_exception = lambda kind, err, tb: messagebox.showerror('DJ Discord Mic', str(err))
    Mic(window, args.model)
    window.mainloop()
