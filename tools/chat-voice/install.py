"""Run with 64-bit Python 3.12 on Windows. Does not start microphone capture."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import urllib.request
import venv

home = Path(os.environ["LOCALAPPDATA"]) / "Microchip" / "faf-voice"
venv.create(home / "venv", with_pip=True)
python = home / "venv/Scripts/python.exe"
subprocess.run([python, "-m", "pip", "install", "--only-binary=:all:",
                "pywhispercpp==1.5.1", "sounddevice==0.5.3"], check=True)
model = home / "ggml-base.en.bin"
digest = "a03779c86df3323075f5e796cb2ce5029f00ec8869eee3fdfb897afe36c6d002"


def verified(path):
    with path.open("rb") as data:
        return hashlib.file_digest(data, "sha256").hexdigest() == digest


if not model.exists() or not verified(model):
    part = model.with_suffix(".download")
    urllib.request.urlretrieve("https://huggingface.co/ggerganov/whisper.cpp/resolve/main/" + model.name, part)
    if not verified(part):
        raise RuntimeError("Unexpected Whisper model checksum")
    part.replace(model)
shutil.copyfile(Path(__file__).with_name("worker.py"), home / "worker.py")
print("Voice chat installed. Leave the input ID blank for Windows default or choose an input below.")
subprocess.run([python, "-m", "sounddevice"], check=True)
