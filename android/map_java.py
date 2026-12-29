"""Stage the Android OpenJDK runtime for Neroxis. Called by android/app/build.gradle.kts."""

import hashlib
import http.client
import re
import shutil
import socket
import ssl
import sys
import tarfile
import time
import urllib.error
import urllib.request
from pathlib import Path

SKIPPED = (
    "ct.sym",
    "jexec",
    "jspawnhelper",
    "libfontmanager.so",
    "libfreetype.so",
    "libinstrument.so",
    "libjdwp.so",
    "libtinyiconv.so",
)


def source(name):
    """The address without https:// and the digest of an archive: LIBRARY map-java in cmake/settings/tools.cmake."""
    text = (Path(__file__).resolve().parents[1] / "cmake/settings/tools.cmake").read_text(encoding="utf-8")
    row = re.search(r"^scfa_library\(map-java RELEASE (\S+)\n(?:  .*\n)+", text, re.MULTILINE)
    url = re.search(rf"^  URL {name} https://([^\s)]+)", row[0], re.MULTILINE)[1]
    return url.replace("<release>", row[1]), re.search(rf"^  SHA256 {name} ([0-9a-f]{{64}})", row[0], re.MULTILINE)[1]


def passes(error):
    """Whether another try can succeed, as cmake/ScfaNetwork.cmake decides it."""
    if isinstance(error, urllib.error.HTTPError):
        return error.code in (408, 429, 500, 502, 503, 504, 522, 524)
    reason = getattr(error, "reason", error)  # URLError has the error of the connection in it
    return not isinstance(reason, (ssl.SSLCertVerificationError, socket.gaierror, ConnectionRefusedError))


def fetch(url):
    """What is at <url>. A server that refuses for the moment, or a connection that breaks, is asked again."""
    for wait in (1, 2, 4, 8, 16, None):
        try:
            with urllib.request.urlopen(url, timeout=90) as response:  # noqa: S310 # archive() gives it https alone
                return response.read()
        except (OSError, http.client.HTTPException) as error:
            if wait is None or not passes(error):
                raise
        time.sleep(wait)
    raise AssertionError("the last try returns or raises")


def archive(name, cache):
    file = cache / (name + ".tar.xz")
    url, sha256 = source(name)
    if not file.exists() or hashlib.sha256(file.read_bytes()).hexdigest() != sha256:
        data = fetch(f"https://{url}")
        if hashlib.sha256(data).hexdigest() != sha256:
            raise ValueError(f"Android OpenJDK SHA-256 mismatch for {file.name}")
        file.write_bytes(data)
    return file


def stage(abi, out):
    binaries = {"arm64-v8a": "bin-arm64", "x86_64": "bin-x86_64"}[abi]
    shutil.rmtree(out, ignore_errors=True)  # an older runtime may have had files that this one has not
    out.mkdir(parents=True, exist_ok=True)
    for name in ("universal", binaries):
        with tarfile.open(archive(name, out.parent), "r|xz") as package:
            for entry in package:
                # The legal/ links repeat java.base's license. Keep the actual notices, skip links,
                # developer tools, desktop fonts and the compiler's symbol table. The generator draws no text, and
                # this libfreetype.so is aligned for pages of 4 KB. Only the debugger and Java agents need
                # libtinyiconv.so, whose license legal/ does not have.
                path = Path(entry.name)
                if not entry.isfile() or path.is_absolute() or ".." in path.parts:
                    continue
                if path == Path("bin/java"):
                    target = out / "libscfa_java.so"
                elif path.parts[0] in ("lib", "legal", "conf", "release") and not (
                    path.parts[:2] == ("lib", "fonts") or path.name in SKIPPED
                ):
                    target = out / "runtime" / path
                else:
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                with package.extractfile(entry) as source, target.open("wb") as dest:
                    shutil.copyfileobj(source, dest)
    for required in ("libscfa_java.so", "runtime/lib/modules", "runtime/lib/server/libjvm.so", "runtime/lib/libjli.so"):
        if not (out / required).is_file():
            raise ValueError(f"Android OpenJDK is missing {required}")


if __name__ == "__main__":
    stage(sys.argv[1], Path(sys.argv[2]))
