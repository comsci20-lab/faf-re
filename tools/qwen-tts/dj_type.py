"""Persistent desktop composer for the DJ v2 virtual microphone."""
import threading
import tkinter as tk
from tkinter import ttk

from discord_mic import AQUA, BG, INK, MUTED, PANEL, SpeechSession, launch


class Composer(SpeechSession):
    def __init__(self, root, model):
        super().__init__(root, model)
        self.current = None
        self.ready = False
        root.title('DJ Type to Talk')
        root.configure(bg=BG, padx=22, pady=18)
        root.minsize(580, 340)
        root.protocol('WM_DELETE_WINDOW', self.quit)
        header = tk.Frame(root, bg=BG)
        header.pack(fill='x')
        tk.Label(header, text='DJ Type to Talk', font=('Segoe UI', 18, 'bold'),
                 fg=INK, bg=BG).pack(side='left')
        self.pin = tk.BooleanVar()
        ttk.Checkbutton(header, text='Keep on top', variable=self.pin,
                        command=lambda: root.attributes('-topmost', self.pin.get())).pack(side='right')
        tk.Label(root, text='DJ v2   /   Natural voice     •     Discord input: CABLE Output',
                 font=('Segoe UI', 10), bg=BG, fg=AQUA).pack(anchor='w', pady=(4, 14))
        self.entry = tk.Text(root, width=49, height=5, wrap='word', font=('Segoe UI', 14),
                             bg=PANEL, fg=INK, insertbackground=AQUA, padx=14, pady=12,
                             selectbackground='#365472', bd=0, highlightthickness=1,
                             highlightbackground=PANEL, highlightcolor=AQUA)
        self.entry.pack(fill='both', expand=True)
        self.entry.bind('<Return>', self.send)
        self.entry.bind('<Shift-Return>', self.newline)
        self.entry.focus_set()
        tk.Label(root, text='Enter to speak     •     Shift+Enter for a new line     •     Esc to stop',
                 font=('Segoe UI', 10), bg=BG, fg=MUTED).pack(anchor='w', pady=9)
        self.speech_options()
        bar = tk.Frame(root, bg=BG)
        bar.pack(fill='x')
        self.status = tk.Label(bar, text='Checking VB-CABLE…', bg=BG, fg=INK,
                               font=('Segoe UI', 10), wraplength=310, justify='left')
        self.status.pack(side='left')
        self.speak = tk.Button(bar, text='Speak', bg=AQUA, fg=BG, font=('Segoe UI', 11, 'bold'),
                               command=self.send, width=10, bd=0, pady=7, state='disabled')
        self.speak.pack(side='right')
        self.stop_button = tk.Button(bar, text='Stop', bg=PANEL, fg=INK, font=('Segoe UI', 11),
                                     command=self.stop, width=8, bd=0, pady=7, state='disabled')
        self.stop_button.pack(side='right', padx=9)
        root.bind('<Escape>', self.stop)
        threading.Thread(target=self.worker, daemon=True).start()
        self.jobs.put(None)
        root.after(40, self.poll)

    def newline(self, event):
        if self.entry.tag_ranges('sel'):
            self.entry.delete('sel.first', 'sel.last')
        self.entry.insert('insert', '\n')
        return 'break'

    def send(self, event=None):
        line = self.entry.get('1.0', 'end-1c').strip()
        if self.ready and line:
            if len(line) > 2000:
                self.status.config(text='Split your message into 2,000 characters or fewer.')
            elif len(self.backlog) >= 4:
                self.status.config(text='Queue full. Your draft is still here.')
            else:
                self.entry.delete('1.0', 'end')
                self.backlog.append((line, self.monitor.get(), self.options()))
                self.advance()
        self.entry.focus_set()
        return 'break'

    def advance(self):
        if self.current is None and self.backlog:
            self.current = self.backlog.pop(0)
            self.cancel.clear()
            self.jobs.put_nowait(self.current)
        active = self.current is not None
        self.speak.config(text='Queue' if active else 'Speak', command=self.send, state='normal')
        self.stop_button.config(state='normal' if active else 'disabled')
        self.status.config(text=f'Speaking   •   {len(self.backlog)} queued' if active else 'Ready to speak')

    def stop(self, event=None):
        if self.current is not None:
            super().stop()
            self.ready = False
            self.speak.config(state='disabled')
            self.status.config(text='Stopping…')

    def retry(self):
        self.speak.config(state='disabled')
        self.status.config(text='Checking VB-CABLE…')
        self.jobs.put_nowait(None)

    def poll(self):
        while not self.events.empty():
            kind, text = self.events.get_nowait()
            if kind == 'ready':
                self.current = None
                self.ready = True
                self.advance()
                if self.current is None and text.startswith(('Mic only', 'AI ')):
                    self.status.config(text=text)
            elif kind == 'review':
                self.review_text(text)
            elif kind == 'error':
                self.ready = False
                if self.current:
                    unsent = [job[0] for job in [self.current, *self.backlog]]
                    self.entry.insert('1.0', '\n'.join(unsent) + '\n')
                self.current = None
                self.backlog.clear()
                self.status.config(text=text)
                self.speak.config(text='Retry', command=self.retry, state='normal')
                self.stop_button.config(state='disabled')
            else:
                self.status.config(text=text)
        self.root.after(40, self.poll)


if __name__ == '__main__':
    launch(Composer, 'DJ Type to Talk')
