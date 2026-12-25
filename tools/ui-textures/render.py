"""Draws pages of the design (render.html, extract.html) with headless Chrome, several at once.

Used by build.py and extract.py; on its own, `python render.py <faction> <screen> <out.png>` draws the screen's frame
layer (no text, no pictures, no buttons) for a look.
"""
import base64
import concurrent.futures
import contextlib
import glob
import html
import json
import os
import pathlib
import queue
import re
import select
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CHROME_CANDIDATES = [
    os.environ.get('CHROME', ''),
    r'C:\Program Files\Google\Chrome\Application\chrome.exe',
    r'C:\Program Files (x86)\Google\Chrome\Application\chrome.exe',
    os.path.expandvars(r'%LOCALAPPDATA%\Google\Chrome\Application\chrome.exe'),  # installed for one user
    '/usr/bin/google-chrome', '/usr/bin/chromium', '/usr/bin/chromium-browser',
    # macOS puts no app's program on PATH
    '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
    os.path.expanduser('~/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'),
    '/Applications/Chromium.app/Contents/MacOS/Chromium',
]


# Chrome without its windows, a program of its own, where Playwright and Puppeteer put it for one user.
HEADLESS_SHELLS = [
    r'%LOCALAPPDATA%\ms-playwright\chromium_headless_shell-*\*\*headless*shell.exe',
    r'%USERPROFILE%\.cache\puppeteer\chrome-headless-shell\*\*\chrome-headless-shell.exe',
]


def policy_folder():
    """The folder that a policy of Windows makes Google Chrome keep its files in, or None. It wins over
    --user-data-dir, so each Chrome started here would take the user's own profile, and end with status 21 while
    another Chrome has it: https://chromeenterprise.google/policies/#UserDataDir"""
    if os.name != 'nt':
        return None
    import winreg

    for root in (winreg.HKEY_LOCAL_MACHINE, winreg.HKEY_CURRENT_USER):
        with contextlib.suppress(OSError), winreg.OpenKey(root, r'SOFTWARE\Policies\Google\Chrome') as key:
            folder = winreg.QueryValueEx(key, 'UserDataDir')[0]
            if folder:
                return folder
    return None


def headless_shell():
    """The newest of the HEADLESS_SHELLS, or None."""
    found = [path for pattern in HEADLESS_SHELLS for path in glob.glob(os.path.expandvars(pattern))]
    return max(found, key=os.path.getmtime, default=None)


def chrome():
    named = os.environ.get('CHROME')
    folder = None if named else policy_folder()
    for c in CHROME_CANDIDATES:
        if folder and '\\google\\chrome\\' in c.lower():
            continue
        if c and os.path.isfile(c) and os.access(c, os.X_OK):
            return c
        if c and c == named:
            raise SystemExit('CHROME is no program: ' + c)
    if folder:
        found = headless_shell()
        if not found:
            raise SystemExit(
                'A policy of Windows (UserDataDir) makes every Chrome use %s, so none can draw beside the one that is '
                'open. "npx playwright install chromium-headless-shell" installs one that can, or set CHROME to '
                'its path' % folder
            )
        return found
    found = shutil.which('chrome') or shutil.which('google-chrome') or shutil.which('chromium') or headless_shell()
    if not found:
        raise SystemExit('Chrome not found; set CHROME to its path')
    return found


def version(program):
    """The version of the Chrome `program`. Another one can draw the pictures otherwise."""
    if os.name != 'nt' or 'headless' in os.path.basename(program):
        return watched([program, '--version'])[0].decode().strip()
    # On Windows Chrome opens a window in place of an answer, but its file says it.
    import ctypes

    library = ctypes.WinDLL('version')
    size = library.GetFileVersionInfoSizeW(program, None)
    data = ctypes.create_string_buffer(size)
    place, length = ctypes.c_void_p(), ctypes.c_uint()
    if (
        size
        and library.GetFileVersionInfoW(program, 0, size, data)
        and library.VerQueryValueW(data, '\\', ctypes.byref(place), ctypes.byref(length))
    ):
        fixed = (ctypes.c_uint32 * 13).from_address(place.value)  # VS_FIXEDFILEINFO
        if fixed[0] == 0xFEEF04BD:
            high, low = fixed[2], fixed[3]
            return 'Chrome %d.%d.%d.%d' % (high >> 16, high & 0xFFFF, low >> 16, low & 0xFFFF)
    # A script that starts some Chrome: nobody knows which, so its pictures are for this build folder alone.
    return 'a Chrome of unknown version, asked at %d' % time.time_ns()


def command(folder, scale, *options):
    """Chrome's command line: no window, `scale` device pixels per CSS pixel, its files in `folder`, no network.

    With a new folder Chrome asks Google's servers for updates, experiments, the time and more, and checks a dozen
    certificates for that. On a busy Mac one start in some hundreds then waited forever for the lock of the store of
    certificates (crypto_buffer_new_with_pool), which no thread held.
    """
    return [
        chrome(),
        '--headless=new',
        '--disable-gpu',
        '--no-first-run',
        '--hide-scrollbars',
        '--host-resolver-rules=MAP * ^NOTFOUND',
        '--user-data-dir=' + folder,
        '--allow-file-access-from-files',
        '--force-device-scale-factor=%g' % scale,
        *options,
    ]


def check(url, title):
    """The pages' last step is the title "done". What goes wrong before it becomes the title."""
    if title != 'done':
        raise RuntimeError('Chrome could not draw %s\n%s' % (url, title))


class Failed(RuntimeError):
    """It was Chrome that failed, not the page: another one may draw it."""


# How often a Chrome that has not answered is looked at, in seconds, and how many looks in a row must find it waiting.
LOOK = 10
LOOKS = 30
# The share of one thread that a waiting Chrome stays under. Its timers go on: one whose network process stood still
# used 3 % on an Apple M4.
LEAST = 0.25


class Processes:
    """A program that runs, with all that it started."""

    def __init__(self, process):
        self.process = process

    def list(self):
        """Its processes: the number of each, its seconds of processor time, and its state and its part in
        Chrome as text."""
        ended = subprocess.run(
            ['ps', '-A', '-ww', '-o', 'pid=,ppid=,time=,state=,args='], capture_output=True, check=False
        )
        parents, found = {}, {}
        for line in ended.stdout.decode('utf-8', 'replace').splitlines():
            process, parent, used, state, words = line.split(None, 4)
            days, _, used = used.rpartition('-')  # 1-02:03:04 on Linux, 1563:04.05 on macOS
            seconds = int(days or 0) * 86400 + sum(float(n) * 60**i for i, n in enumerate(reversed(used.split(':'))))
            parents.setdefault(int(parent), []).append(int(process))
            kind = re.findall(r'--(?:type|utility-sub-type)=\S+', words) or ['the first process']
            found[int(process)] = seconds, ' '.join(['state', state + ',', *kind])
        mine = [self.process]
        for process in mine:
            mine += parents.get(process, [])
        return [(process, *found[process]) for process in mine if process in found]

    def used(self):
        """The seconds of processor time that they took. Where there is no `ps` nobody can tell: then the time that goes
        by counts as used, and the program as one that works."""
        try:
            return sum(seconds for _, seconds, _ in self.list())
        except FileNotFoundError:
            return time.monotonic()

    def end(self):
        for process, *_ in self.list():
            with contextlib.suppress(ProcessLookupError):
                os.kill(process, signal.SIGKILL)

    def close(self):
        pass


class Job:
    """The same on Windows, where a job object holds the processes. `process` has to be started suspended, so that
    nothing it starts is outside of the job.
    https://learn.microsoft.com/windows/win32/procthread/job-objects"""

    SUSPENDED = 0x4  # CREATE_SUSPENDED

    def __init__(self, process):
        import ctypes

        self.ctypes = ctypes
        self.api = ctypes.WinDLL('kernel32', use_last_error=True)
        for name in ('CreateJobObjectW', 'OpenProcess'):
            getattr(self.api, name).restype = ctypes.c_void_p
        self.job = self.check(self.api.CreateJobObjectW(None, None))
        # PROCESS_SUSPEND_RESUME, PROCESS_SET_QUOTA and PROCESS_TERMINATE
        handle = self.check(self.api.OpenProcess(0x0800 | 0x0100 | 0x0001, False, process))
        try:
            self.check(self.api.AssignProcessToJobObject(ctypes.c_void_p(self.job), ctypes.c_void_p(handle)))
            # ResumeThread asks for the thread, whose handle Python has closed. This one takes the process.
            if ctypes.WinDLL('ntdll').NtResumeProcess(ctypes.c_void_p(handle)):
                raise OSError('Windows does not let process %d run' % process)
        finally:
            self.api.CloseHandle(ctypes.c_void_p(handle))

    def check(self, result):
        if not result:
            raise self.ctypes.WinError(self.ctypes.get_last_error())
        return result

    def list(self):
        class Numbers(self.ctypes.Structure):  # JOBOBJECT_BASIC_PROCESS_ID_LIST
            _fields_ = [  # noqa: RUF012 # ctypes reads it from the class
                ('assigned', self.ctypes.c_uint32),
                ('count', self.ctypes.c_uint32),
                ('processes', self.ctypes.c_size_t * 1024),
            ]

        numbers = Numbers()
        self.check(
            self.api.QueryInformationJobObject(
                self.ctypes.c_void_p(self.job), 3, self.ctypes.byref(numbers), self.ctypes.sizeof(numbers), None
            )
        )
        found = []
        for process in numbers.processes[: numbers.count]:
            handle = self.api.OpenProcess(0x1000, False, self.ctypes.c_ulong(process))  # to ask about it, no more
            if handle:
                times = (self.ctypes.c_uint64 * 4)()  # its start, its end, in the system, in the program
                self.api.GetProcessTimes(
                    self.ctypes.c_void_p(handle), *(self.ctypes.byref(times, 8 * i) for i in range(4))
                )
                self.api.CloseHandle(self.ctypes.c_void_p(handle))
                found.append((process, (times[2] + times[3]) / 1e7, 'chrome.exe'))
        return found

    def used(self):
        times = (self.ctypes.c_uint64 * 6)()  # JOBOBJECT_BASIC_ACCOUNTING_INFORMATION, also of those that ended
        self.check(
            self.api.QueryInformationJobObject(
                self.ctypes.c_void_p(self.job), 1, times, self.ctypes.sizeof(times), None
            )
        )
        return (times[0] + times[1]) / 1e7

    def end(self):
        self.api.TerminateJobObject(self.ctypes.c_void_p(self.job), 1)

    def close(self):
        self.api.CloseHandle(self.ctypes.c_void_p(self.job))


class Machine:
    """Tells whether this computer had a thread to spare since the last time it was asked."""

    def __init__(self):
        self.idle, self.time = self.idled(), time.monotonic()

    def idled(self):
        """The seconds that all threads together had nothing to do."""
        if hasattr(os, 'getloadavg'):
            return None
        import ctypes

        idle = ctypes.c_uint64()
        ctypes.windll.kernel32.GetSystemTimes(ctypes.byref(idle), None, None)
        return idle.value / 1e7

    def has_room(self):
        if self.idle is None:
            return os.getloadavg()[0] <= (os.cpu_count() or 1) - 1
        idle, now = self.idled(), time.monotonic()
        room = idle - self.idle >= now - self.time
        self.idle, self.time = idle, now
        return room


# GUARDED(build): a Chrome is stuck when it waits, not when it takes long.
#   Why: other programs can slow a Chrome down to any degree, and ending one that works fails a good build. One that
#     waits for ever would stop the build for good. So each look asks for all of these: its processes used less than
#     LEAST of a thread, the computer had a thread to spare for them, and nothing new came from it.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/tools/ui-textures/README.md#a-chrome-that-is-stuck
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tools/ui-textures/test_render.py fails when one that works
#     is ended, when one that waits is not, or when there is no second start.
#   To change it: stop a process of a real Chrome and read what the others still use, then change the numbers, the
#     README and the test together.
class Watch:
    """Looks at a Chrome that has not answered yet. A Chrome that computes for ever is not stuck for it."""

    def __init__(self, processes):
        self.processes = processes
        self.machine = Machine()
        self.used, self.time = processes.used(), time.monotonic()
        self.seen = 0
        self.waited = 0

    def look(self, seen):
        """To be called every LOOK seconds. `seen` counts what came from this Chrome. Ends one that is stuck and
        returns what it was doing."""
        used, now = self.processes.used(), time.monotonic()
        waits = used - self.used < LEAST * (now - self.time) and seen == self.seen
        self.waited = self.waited + 1 if self.machine.has_room() and waits else 0
        self.used, self.time, self.seen = used, now, seen
        if self.waited < LOOKS:
            return None
        text = ['A Chrome waited in %d looks in a row, one every %g s. Its processes:' % (LOOKS, LOOK)]
        text += ['  %d: %.2f s of processor time, %s' % each for each in self.processes.list()]
        self.processes.end()
        return '\n'.join([*text, 'It said:', ''])


def watched(words, picture=None):
    """Runs a Chrome that ends by itself, and returns its output and what it said. `picture` is a file it writes."""
    windows = os.name == 'nt'
    process = subprocess.Popen(
        words, stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=Job.SUSPENDED if windows else 0
    )
    processes = stuck = None
    try:
        processes = (Job if windows else Processes)(process.pid)
        watch = Watch(processes)
        while True:
            try:
                out, said = process.communicate(timeout=LOOK)
                break
            except subprocess.TimeoutExpired as so_far:
                drawn = os.path.getsize(picture) if picture and os.path.exists(picture) else 0
                stuck = stuck or watch.look(drawn + len(so_far.output or b''))
    except BaseException:
        if processes:
            processes.end()
        process.kill()
        process.communicate()
        raise
    finally:
        if processes:
            processes.close()
    said = said.decode('utf-8', 'replace')[-4000:]
    if stuck:
        raise Failed(stuck + said)
    if process.returncode:
        raise Failed('Chrome ended with status %d:\n%s' % (process.returncode, said))
    return out, said


class PipeRefused(RuntimeError):
    """This Chrome takes no orders over a pipe."""


class Chrome:
    """A Chrome that draws one page after another: starting one for each page took longer than the pages.

    It takes orders over a pipe and answers there. A message is a JSON text that ends with a zero byte:
    https://chromedevtools.github.io/devtools-protocol/
    """

    def __init__(self, folder, scale):
        import fcntl

        self.scale = scale
        self.log = os.path.join(folder, 'chrome.log')
        self.count = 0
        self.unread = b''
        self.events = []
        self.orders = self.answers = self.process = None
        words = command(folder, scale, '--remote-debugging-pipe', 'about:blank')
        given = []
        try:
            try:
                orders, self.orders = os.pipe()
                given.append(orders)
                self.answers, answers = os.pipe()
                given.append(answers)
                # Chrome reads descriptor 3 and writes 4. The numbers given away start at 5, so none is another's place.
                with open(self.log, 'wb') as log:
                    for mine in (log.fileno(), log.fileno(), orders, answers):
                        given.append(fcntl.fcntl(mine, fcntl.F_DUPFD_CLOEXEC, 5))  # noqa: PERF401 # each has to be closed
                self.process = os.posix_spawn(
                    words[0],
                    words,
                    os.environ,
                    file_actions=[(os.POSIX_SPAWN_DUP2, mine, place) for place, mine in enumerate(given[2:], 1)],
                )
            finally:
                for mine in given:
                    os.close(mine)
            self.arrivals = select.poll()  # select.select() takes no descriptor over 1023
            self.arrivals.register(self.answers, select.POLLIN)
            self.order('Browser.getVersion')
        except BaseException:
            if self.process:
                os.kill(self.process, signal.SIGTERM)  # one that refuses the pipe does not end with it
            self.close()
            raise

    def said(self):
        """The end of what Chrome wrote to its standard output and error."""
        with open(self.log, 'rb') as f:
            f.seek(max(0, f.seek(0, os.SEEK_END) - 4000))
            return f.read().decode('utf-8', 'replace')

    def message(self):
        parts = [self.unread]
        watch, looked = None, time.monotonic()
        while b'\0' not in parts[-1]:
            # Where a policy forbids the pipe, Chrome says so, goes on running and never answers:
            # https://chromeenterprise.google/policies/#RemoteDebuggingAllowed
            while not self.arrivals.poll(min(1, LOOK) * 1000):
                if 'remote debugging is disallowed' in self.said():
                    raise PipeRefused(self.said())
                if watch is None:
                    watch = Watch(Processes(self.process))
                elif time.monotonic() - looked >= LOOK:
                    looked = time.monotonic()
                    stuck = watch.look(len(parts) - 1)
                    if stuck:
                        raise Failed(stuck + self.said())
            parts.append(os.read(self.answers, 1 << 20))
            if not parts[-1]:
                raise Failed('Chrome ended:\n' + self.said())
        text, _, self.unread = b''.join(parts).partition(b'\0')
        message = json.loads(text)
        if message.get('method') == 'Inspector.targetCrashed':
            raise Failed('The page crashed in Chrome:\n' + self.said())
        return message

    def order(self, method, page=None, **params):
        """Gives an order, to `page` or to Chrome itself, and returns its answer. What Chrome tells before the answer
        goes to `events`."""
        self.count += 1
        order = {'id': self.count, 'method': method, 'params': params}
        if page:
            order['sessionId'] = page
        with contextlib.suppress(BrokenPipeError):  # message() tells why Chrome ended
            os.write(self.orders, json.dumps(order).encode() + b'\0')
        while True:
            answer = self.message()
            if answer.get('id') == self.count:
                if 'error' in answer:
                    raise Failed('Chrome refused %s: %s' % (method, answer['error']['message']))
                return answer['result']
            self.events.append(answer)

    def open(self, url, size):
        """Loads `url` on a new transparent page of `size` CSS pixels and returns it as (target, session)."""
        target = self.order('Target.createTarget', url='about:blank', newWindow=True)['targetId']
        page = self.order('Target.attachToTarget', targetId=target, flatten=True)['sessionId']
        self.order('Inspector.enable', page)
        self.order('Page.enable', page)
        self.order(
            'Emulation.setDeviceMetricsOverride',
            page,
            width=size[0],
            height=size[1],
            deviceScaleFactor=self.scale,
            mobile=False,
        )
        self.order('Emulation.setDefaultBackgroundColorOverride', page, color={'r': 0, 'g': 0, 'b': 0, 'a': 0})
        self.order('Page.setLifecycleEventsEnabled', page, enabled=True)
        self.events = []
        answer = self.order('Page.navigate', page, url=url)
        title = answer.get('errorText')
        if not title:
            # the empty page before it can tell of its own end this late, so only the answer's loader counts
            while not any(
                e['method'] == 'Page.lifecycleEvent'
                and e['params']['name'] == 'load'
                and e['params']['loaderId'] == answer['loaderId']
                for e in self.events
            ):
                self.events.append(self.message())
            title = self.order('Runtime.evaluate', page, expression='document.title')['result']['value']
        check(url, title)
        return target, page

    def picture(self, url, size):
        target, page = self.open(url, size)
        # the fast setting makes a larger file of the same pixels
        png = self.order('Page.captureScreenshot', page, format='png', optimizeForSpeed=True)['data']
        self.order('Target.closeTarget', targetId=target)
        return base64.b64decode(png)

    def text(self, url):
        target, page = self.open(url, (1920, 1080))
        text = self.order('Runtime.evaluate', page, expression='document.getElementById("out").textContent')
        self.order('Target.closeTarget', targetId=target)
        return text['result']['value']

    def close(self):
        """Ends it. Its pages are done, so how it ends makes no difference to them."""
        for mine in (self.orders, self.answers):  # the end of the orders ends it
            if mine is not None:
                os.close(mine)
        watch, looked = None, time.monotonic()
        while self.process and not os.waitpid(self.process, os.WNOHANG)[0]:
            time.sleep(0.01)
            if time.monotonic() - looked >= LOOK:
                looked = time.monotonic()
                watch = watch or Watch(Processes(self.process))
                stuck = watch.look(0)
                if stuck:
                    print(stuck + self.said(), file=sys.stderr, flush=True)


class ChromeForEachPage:
    """The same with a Chrome of its own for each page, where Chrome gets no orders over a pipe: Python can't give a
    program descriptors 3 and 4 on Windows, and a policy can forbid it."""

    def __init__(self, folder, scale):
        self.folder = folder
        self.scale = scale

    def run(self, url, size, *options, picture=None):
        """Loads `url` in a window of `size` CSS pixels and returns the page's HTML. `picture` is the file that Chrome
        writes meanwhile."""
        folder = tempfile.mkdtemp(dir=self.folder)
        try:
            out, said = watched(
                command(
                    folder,
                    self.scale,
                    '--window-size=%d,%d' % size,
                    '--virtual-time-budget=4000',
                    '--dump-dom',
                    *options,
                    url,
                ),
                picture,
            )
        finally:
            shutil.rmtree(folder, ignore_errors=True)
        page = out.decode('utf-8', 'replace')
        title = re.search('<title>(.*?)</title>', page, re.DOTALL)
        if not title:
            raise Failed('Chrome gave no page:\n' + said)
        check(url, html.unescape(title[1]))
        return page

    def picture(self, url, size):
        path = os.path.join(self.folder, 'page.png')
        # At first the page is lower than its window by the bars of a window that shows. Chrome makes it higher before
        # it takes the picture, but doesn't wait until the new part is drawn: that part lies below what is asked for.
        self.run(
            url, (size[0], size[1] + 200), '--default-background-color=00000000', '--screenshot=' + path, picture=path
        )
        png = pathlib.Path(path).read_bytes()
        os.remove(path)
        return png

    def text(self, url):
        page = self.run(url, (1920, 1080))
        return html.unescape(re.search('<body.*<pre id="out">(.+?)</pre>', page, re.DOTALL)[1])

    def close(self):
        pass


def group_limits(read):
    """The threads and the bytes of memory that Linux's control groups leave this program, for a container has fewer
    than its computer: two lists, empty without a limit. `read` gives the text of a file, '' when it is not there. The
    same as scfa_cgroup_limits in cmake/launch/systems/linux.cmake, where the formats are explained."""
    cpus, sizes = [], []
    for line in read('/proc/self/cgroup').splitlines():
        controllers, group = line.split(':', 2)[1:]
        for name in {'', 'cpu', 'memory'}.intersection(controllers.split(',')):
            root = pathlib.PurePosixPath('/sys/fs/cgroup', name)
            folder = root / group.lstrip('/')
            for place in (folder, *folder.parents):
                if not place.is_relative_to(root):
                    break
                quota = (
                    read(f'{place}/cpu.max')
                    or read(f'{place}/cpu.cfs_quota_us') + ' ' + read(f'{place}/cpu.cfs_period_us')
                ).split()
                if len(quota) == 2 and quota[0].isdigit():
                    cpus.append(max(1, -(-int(quota[0]) // int(quota[1]))))
                size = (read(f'{place}/memory.max') or read(f'{place}/memory.limit_in_bytes')).strip()
                if size.isdigit():
                    sizes.append(int(size))
    return cpus, sizes


def read_or_nothing(path):
    try:
        return pathlib.Path(path).read_text(encoding='utf-8')
    except OSError:
        return ''


def threads():
    """How many threads of this computer this program may use."""
    allowed = len(os.sched_getaffinity(0)) if hasattr(os, 'sched_getaffinity') else os.cpu_count() or 1
    return min([allowed, *group_limits(read_or_nothing)[0]])


def memory():
    """The bytes of memory of this computer that this program may use."""
    if hasattr(os, 'sysconf'):
        size = os.sysconf('SC_PAGE_SIZE') * os.sysconf('SC_PHYS_PAGES')
        return min([size, *group_limits(read_or_nothing)[1]])
    import ctypes

    status = (ctypes.c_uint64 * 8)(64)  # MEMORYSTATUSEX, which starts with its own size
    ctypes.windll.kernel32.GlobalMemoryStatusEx(status)
    return status[1]


# The memory of the computer that one Chrome is counted with. Ten of them and this program took 6.4 GB, but a build has
# its compilers beside them.
MEMORY_OF_ONE = 2 << 30


# GUARDED(speed): a Chrome for every two jobs, and as many jobs as the computer has threads.
#   Why: each Chrome is several processes, and this program cuts the pictures beside them. On 10 threads the archive
#     took 9 to 11 s with 5 Chromes, 11 to 12 s with 10, and a minute with a new one for each page, one at a time.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/tools/ui-textures/README.md#how-many-chromes
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tools/ui-textures/test_render.py fails when the number is
#     fixed or no longer follows the threads, the jobs and the memory.
#   To change it: time `build.py --jobs N` for several N, then change this block, the README and the test together.
def at_once(jobs=None):
    """How many Chromes draw at once where `jobs` programs may run, by default one for each thread."""
    return max(1, min((jobs or threads()) // 2, memory() // MEMORY_OF_ONE))


class Painter:
    """Draws pages of the design at `scale` device pixels per CSS pixel. A page that is asked for is drawn as soon as
    one of the Chromes is free, and its result is a future: the order in which pages end changes nothing."""

    def __init__(self, scale, jobs=None):
        self.scale = scale
        self.chromes = at_once(jobs)
        self.folder = tempfile.mkdtemp(prefix='ui-textures-')
        self.pages = 0
        self.pipe = hasattr(os, 'posix_spawn')
        self.lock = threading.Lock()
        self.waiting = 0  # the pages that have no Chrome yet
        self.finished = False
        self.free = queue.LifoQueue()  # a Chrome that waits for a page, or None for one that has not been started
        for _ in range(self.chromes):
            self.free.put(None)
        self.pool = concurrent.futures.ThreadPoolExecutor(self.chromes)

    def picture(self, faction, screen, cells, size, frames=None):
        """Asks for `cells` (layers, see render.html) drawn for `faction` on a page of `size` CSS pixels: the future
        of a PNG file, which may have empty rows below them. Cell positions and sizes are in CSS pixels. `frames` for
        screen 'frames'."""
        job = {'screen': screen, 'cells': cells, 'frames': frames or []}
        return self.submit('picture', self.url('render.html', faction, job), size)

    def controls(self, faction, screen, controls):
        """Asks for `controls` (see extract.html) of `faction`: the future of a JSON text."""
        return self.submit('text', self.url('extract.html', faction, {'screen': screen, 'controls': controls}))

    def submit(self, *page):
        with self.lock:
            self.waiting += 1
        return self.pool.submit(self.draw, *page)

    def url(self, page, faction, job):
        self.pages += 1
        path = pathlib.Path(self.folder, 'job%d.js' % self.pages)
        path.write_text('window.JOB = ' + json.dumps(job) + ';', encoding='utf-8')
        return '%s#%s/%s' % (pathlib.Path(HERE, page).as_uri(), faction, path.as_uri())

    def draw(self, how, *page):
        """Has a free Chrome draw. In place of one that fails another starts, once."""
        one = self.free.get()
        with self.lock:
            self.waiting -= 1
        try:
            for last in (False, True):
                try:
                    one = one or self.start()
                    return getattr(one, how)(*page)
                except Failed as failed:
                    if one:
                        one.close()
                        one = None
                    if last:
                        raise
                    print('%s\nAnother Chrome starts.' % failed, file=sys.stderr, flush=True)
        finally:
            self.free.put(one)
            self.end_free()

    def start(self):
        folder = tempfile.mkdtemp(dir=self.folder)
        if self.pipe:
            try:
                return Chrome(folder, self.scale)
            except PipeRefused:
                self.pipe = False
        return ChromeForEachPage(folder, self.scale)

    def finish(self):
        """Nothing more will be asked for: each Chrome ends when no page is left for it."""
        self.finished = True
        self.end_free()

    def end_free(self):
        """Ends the Chromes that no page needs. While one page has none yet, all stay: it takes the next free one."""
        with self.lock:
            if not self.finished or self.waiting:
                return
        self.end()

    def end(self):
        while True:
            try:
                one = self.free.get_nowait()
            except queue.Empty:
                return
            if one:
                one.close()

    def __enter__(self):
        return self

    def __exit__(self, failed, *_):
        self.pool.shutdown(cancel_futures=bool(failed))
        self.end()
        shutil.rmtree(self.folder, ignore_errors=True)


if __name__ == '__main__':
    fac, screen, path = sys.argv[1:4]
    with Painter(scale=1) as painter:
        png = painter.picture(
            fac, screen, [{'x': 0, 'y': 0, 'scale': 1, 'state': 'up', 'hide': ['[data-id]']}], (1920, 1080)
        ).result()
    pathlib.Path(path).write_bytes(png)
    print(path)
