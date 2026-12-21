"""Stage the Android OpenJDK 25 runtime for Neroxis. Called by android/app/build.gradle.kts."""

import hashlib
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path


REVISION = "599cf8df6e7e23f029e9d038fded0d25765aca42"
BASE = f"https://raw.githubusercontent.com/FCL-Team/FoldCraftLauncher/{REVISION}/FCL/src/main/jreAssets/app_runtime/java/jre25/"
SHA256 = {
    "universal": "812ba03f24873b4ca566f6dfda611e3133088188f96efc9d4b49d7f63ede5b0a",
    "bin-arm64": "b2b4355226ce51c9e2328c5e5329bf45765410a1fd8f97fb3ba7b716680cabda",
    "bin-x86_64": "ca55e166844cd307a390be3d1ba03db2fedc4da43c16a7797d9089f88f807855",
}


def archive(name, cache):
    file = cache / (name + ".tar.xz")
    if not file.exists() or hashlib.sha256(file.read_bytes()).hexdigest() != SHA256[name]:
        with urllib.request.urlopen(BASE + file.name, timeout=90) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != SHA256[name]:
            raise ValueError(f"Android OpenJDK SHA-256 mismatch for {file.name}")
        file.write_bytes(data)
    return file


def stage(abi, out):
    binaries = {"arm64-v8a": "bin-arm64", "x86_64": "bin-x86_64"}[abi]
    out.mkdir(parents=True, exist_ok=True)
    for name in ("universal", binaries):
        with tarfile.open(archive(name, out.parent), "r|xz") as package:
            for entry in package:
                # The legal/ links repeat java.base's license. Keep the actual notices, skip links,
                # developer tools, desktop fonts and the compiler's symbol table.
                path = Path(entry.name)
                if not entry.isfile() or path.is_absolute() or ".." in path.parts:
                    continue
                if path == Path("bin/java"):
                    target = out / "libscfa_java.so"
                elif path.parts[0] in ("lib", "legal", "conf", "release") and not (
                    path.parts[:2] == ("lib", "fonts") or path.name in ("ct.sym", "jexec", "jspawnhelper")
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
