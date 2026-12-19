"""Checks that the Windows programs of a release carry the engine's own data, before anything is signed or published.

usage: check_embedded_data.py --data data/scfa zips/scfa-engine-*-x64.zip zips/scfa-engine-*-x86.zip [main_x64.exe ...]

FAF Develop takes the exe alone (issue #700), so the engine's Lua hooks and modules, its effect files and its interface
textures travel inside it: scfa.nx2, in the SCFA_DATA resource as a zstd-compressed tar (cmake/ScfaDataArchive.cmake).
Each program, given by itself or read from its package (main_x64.exe, main.exe, server_x64.exe), must hold that
resource, and its
scfa.nx2 every file of the commit's data/scfa with the same bytes (line ends aside: a Windows checkout writes CRLF) and
the interface textures (textures/ui/). A package must not carry a loose scfa/ folder or scfa-ui.nx2 next to the exe:
a release build leaves them out, so they would only be dead weight that looks like the data in use.
"""

import argparse
import io
import os
import struct
import sys
import tarfile
import zipfile

GAMES = ("main_x64.exe", "main.exe")
PROGRAMS = GAMES + ("server_x64.exe",)
RESOURCE = "SCFA_DATA"
RT_RCDATA = 10
LOOSE = ("scfa/", "scfa-ui.nx2")


def resource(data, name):
    """The bytes of the RCDATA resource `name` in a Windows program, or None when it has none."""
    if data[:2] != b"MZ":
        raise ValueError("not a Windows program")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a Windows program")
    sections, optional_size = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    magic = struct.unpack_from("<H", data, optional)[0]
    directories = optional + (96 if magic == 0x10B else 112)  # PE32 or PE32+
    rva = struct.unpack_from("<I", data, directories + 2 * 8)[0]  # the resource directory
    if rva == 0:
        return None
    table = optional + optional_size

    def offset(address):
        for index in range(sections):
            virtual_size, virtual_address, raw_size, raw_pointer = struct.unpack_from("<IIII", data, table + 40 * index + 8)
            if virtual_address <= address < virtual_address + max(virtual_size, raw_size):
                return raw_pointer + address - virtual_address
        raise ValueError("a resource lies outside every section")

    base = offset(rva)

    def find(directory, key):
        named, numbered = struct.unpack_from("<HH", data, directory + 12)
        for index in range(named + numbered):
            entry_name, target = struct.unpack_from("<II", data, directory + 16 + 8 * index)
            if entry_name & 0x80000000:
                at = base + (entry_name & 0x7FFFFFFF)
                length = struct.unpack_from("<H", data, at)[0]
                entry_key = data[at + 2:at + 2 + 2 * length].decode("utf-16-le")
            else:
                entry_key = entry_name
            if entry_key == key:
                return target
        return None

    level = base
    for key in (RT_RCDATA, name):
        target = find(level, key)
        if target is None or not target & 0x80000000:
            return None
        level = base + (target & 0x7FFFFFFF)
    named, numbered = struct.unpack_from("<HH", data, level + 12)
    if named + numbered == 0:
        return None
    leaf = struct.unpack_from("<I", data, level + 16 + 4)[0]  # the first language
    if leaf & 0x80000000:
        return None
    address, size = struct.unpack_from("<II", data, base + leaf)
    start = offset(address)
    return data[start:start + size]


def zstd_decompress(packed):
    try:
        from compression import zstd  # Python 3.14
        return zstd.decompress(packed)
    except ImportError:
        import zstandard  # older Pythons, with the zstandard package
        return zstandard.ZstdDecompressor().decompressobj().decompress(packed)


def data_archive(program):
    """scfa.nx2 out of a program's SCFA_DATA resource, as a ZipFile."""
    packed = resource(program, RESOURCE)
    if packed is None:
        raise ValueError("has no %s resource" % RESOURCE)
    with tarfile.open(fileobj=io.BytesIO(zstd_decompress(packed))) as tar:
        member = tar.extractfile("scfa.nx2")
        return zipfile.ZipFile(io.BytesIO(member.read()))


def plain(data):
    return data.replace(b"\r\n", b"\n")


def problems(program, data_dir):
    """What is wrong with the data a program carries; empty when it carries all of `data_dir` and the textures."""
    try:
        archive = data_archive(program)
    except (ValueError, KeyError, tarfile.TarError, zipfile.BadZipFile) as error:
        return [str(error)]
    names = set(archive.namelist())
    wrong = []
    for root, folders, files in os.walk(data_dir):
        folders.sort()  # the same order on every system
        for file in sorted(files):
            path = os.path.join(root, file)
            name = os.path.relpath(path, data_dir).replace(os.sep, "/")
            if name not in names:
                wrong.append("lacks %s" % name)
                continue
            with open(path, "rb") as f:
                if plain(f.read()) != plain(archive.read(name)):
                    wrong.append("holds another %s than the commit" % name)
    if not any(name.startswith("textures/ui/") for name in names):
        wrong.append("has no interface textures (textures/ui/)")
    return wrong


def check(path, data_dir):
    """(what was checked, its problems) for each program in `path`, a package or a program."""
    if path.endswith(".zip"):
        found = []
        with zipfile.ZipFile(path) as package:
            names = package.namelist()
            loose = sorted({entry for entry in LOOSE for name in names if name == entry or name.startswith(entry)})
            if loose:
                found.append((path, ["carries %s next to the exe" % ", ".join(loose)]))
            programs = [name for name in names if os.path.basename(name) in PROGRAMS]
            if not any(os.path.basename(name) in GAMES for name in programs):
                found.append((path, ["has no %s" % " or ".join(GAMES)]))
            for name in programs:
                found.append(("%s:%s" % (path, name), problems(package.read(name), data_dir)))
        return found
    with open(path, "rb") as f:
        return [(path, problems(f.read(), data_dir))]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--data", required=True, help="the commit's data/scfa")
    parser.add_argument("paths", nargs="+", help="Windows packages (.zip) or programs (.exe)")
    args = parser.parse_args(argv)
    if not os.path.isdir(args.data):
        print("check_embedded_data: no folder %s" % args.data, file=sys.stderr)
        return 2
    failed = False
    for path in args.paths:
        for what, wrong in check(path, args.data):
            if wrong:
                failed = True
                for line in wrong:
                    print("%s: %s" % (what, line))
            else:
                print("%s: carries the engine's data" % what)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
