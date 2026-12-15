"""Install the optional offline Chat Toaster voice runtime for the current Windows user."""

import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import sysconfig
import tempfile
import urllib.request
import venv


RELEASE = "https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/"
MODELS = {
    "kokoro-v1.0.onnx": "7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5",
    "voices-v1.0.bin": "bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d",
}
PACKAGES = ("kokoro-onnx==0.6.1", "onnxruntime==1.32.0", "espeakng-loader==0.2.4")


def sha256(path):
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


def main():
    if sys.version_info[:2] != (3, 12) or sysconfig.get_platform() != "win-amd64":
        raise SystemExit("Run this installer with 64-bit Python 3.12 on Windows x64.")
    local = Path(os.environ.get("LOCALAPPDATA", ""))
    if not local.is_absolute():
        raise SystemExit("Windows did not supply an absolute LOCALAPPDATA path.")
    worker = Path(__file__).resolve().with_name("worker.py")
    if not worker.is_file():
        raise SystemExit("Keep worker.py next to install.py.")

    home = local / "Microchip" / "faf-kokoro"
    runtime = home / "venv"
    python = runtime / "Scripts" / "python.exe"
    if not python.is_file():
        venv.create(runtime, with_pip=True)
    subprocess.run([
        python, "-I", "-m", "pip", "--isolated", "--require-virtualenv", "--disable-pip-version-check",
        "install", "--only-binary=:all:", *PACKAGES,
    ], check=True)

    # Stage on the same volume so a failed download leaves the existing files untouched.
    with tempfile.TemporaryDirectory(dir=home) as folder:
        stage = Path(folder)
        for name, digest in MODELS.items():
            target = home / name
            if target.is_file() and sha256(target) == digest:
                print(f"Verified {name}")
                continue
            print(f"Downloading {name}", flush=True)
            temp = stage / name
            with urllib.request.urlopen(RELEASE + name, timeout=120) as response, temp.open("wb") as out:
                shutil.copyfileobj(response, out)
            if sha256(temp) != digest:
                raise SystemExit(f"SHA-256 mismatch for {name}. Download discarded.")
            temp.replace(target)
        temp = stage / worker.name
        shutil.copyfile(worker, temp)
        temp.replace(home / worker.name)
    print(f"Chat Toaster voice runtime installed in {home}")


if __name__ == "__main__":
    main()
