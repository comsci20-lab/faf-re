"""check_embedded_data.py: a released exe must carry the engine's data (issue #700)."""

import io
import os
import struct
import tarfile
import tempfile
import unittest
import zipfile

import check_embedded_data as check


def zstd_compress(data):
    try:
        from compression import zstd
        return zstd.compress(data)
    except ImportError:
        import zstandard
        return zstandard.ZstdCompressor().compress(data)


def have_zstd():
    try:
        zstd_compress(b"")
        return True
    except ImportError:
        return False


def program(resources, pe32=False):
    """A Windows program with nothing but a resource section holding each RCDATA resource of `resources`."""
    names = sorted(resources)
    # The section: root directory (RT_RCDATA), the name directory, one language directory per name, the data entries,
    # the names, then the bytes.
    root, types = 0, 16 + 8
    languages = types + 16 + 8 * len(names)
    entries = languages + (16 + 8) * len(names)
    strings = entries + 16 * len(names)
    section = bytearray()
    string_at, at = [], strings
    for name in names:
        string_at.append(at)
        at += 2 + 2 * len(name)
    data_at = []
    at = (at + 7) & ~7
    for name in names:
        data_at.append(at)
        at += (len(resources[name]) + 7) & ~7
    section = bytearray(at)
    rva = 0x1000

    def directory(offset, named, numbered):
        struct.pack_into("<IIHHHH", section, offset, 0, 0, 0, 0, named, numbered)

    directory(root, 0, 1)
    struct.pack_into("<II", section, root + 16, check.RT_RCDATA, 0x80000000 | types)
    directory(types, len(names), 0)
    for index, name in enumerate(names):
        language = languages + 24 * index
        struct.pack_into("<II", section, types + 16 + 8 * index, 0x80000000 | string_at[index], 0x80000000 | language)
        directory(language, 0, 1)
        struct.pack_into("<II", section, language + 16, 0x409, entries + 16 * index)
        struct.pack_into("<IIII", section, entries + 16 * index, rva + data_at[index], len(resources[name]), 0, 0)
        struct.pack_into("<H", section, string_at[index], len(name))
        section[string_at[index] + 2:string_at[index] + 2 + 2 * len(name)] = name.encode("utf-16-le")
        section[data_at[index]:data_at[index] + len(resources[name])] = resources[name]

    optional_size = (96 if pe32 else 112) + 16 * 8
    head = bytearray(0x400)
    head[0:2] = b"MZ"
    struct.pack_into("<I", head, 0x3C, 0x40)
    head[0x40:0x44] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", head, 0x44, 0x14C if pe32 else 0x8664, 1, 0, 0, 0, optional_size, 0x22)
    optional = 0x58
    struct.pack_into("<H", head, optional, 0x10B if pe32 else 0x20B)
    struct.pack_into("<II", head, optional + (96 if pe32 else 112) + 2 * 8, rva, len(section))
    table = optional + optional_size
    head[table:table + 8] = b".rsrc\0\0\0"
    struct.pack_into("<IIII", head, table + 8, len(section), rva, len(section), 0x400)
    return bytes(head) + bytes(section)


def carried(files):
    """SCFA_DATA's bytes for an scfa.nx2 holding `files` (name: bytes)."""
    nx2 = io.BytesIO()
    with zipfile.ZipFile(nx2, "w") as z:
        for name, data in sorted(files.items()):
            z.writestr(name, data)
    tar = io.BytesIO()
    with tarfile.open(fileobj=tar, mode="w", format=tarfile.GNU_FORMAT) as t:
        info = tarfile.TarInfo("scfa.nx2")
        info.size = len(nx2.getvalue())
        t.addfile(info, io.BytesIO(nx2.getvalue()))
    return zstd_compress(tar.getvalue())


DATA = {
    "lua/options/options.lua": b"-- options hook\nlocal x = 1\n",
    "effects/water_hd.fx": b"float4 main() : SV_Target { return 0; }\n",
    "textures/particles/streak.dds": b"DDS \x00\r\n\x01",
}
TEXTURES = {"textures/ui/remaster/uef/panel.dds": b"DDS \x02"}


@unittest.skipUnless(have_zstd(), "needs compression.zstd (Python 3.14) or the zstandard package")
class CheckEmbeddedData(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.data = self.folder.name
        for name, data in DATA.items():
            path = os.path.join(self.data, *name.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(data)

    def tearDown(self):
        self.folder.cleanup()

    def test_a_program_with_the_commits_data_and_the_textures_passes(self):
        for pe32 in (False, True):
            exe = program({"SCFA_DATA": carried({**DATA, **TEXTURES}), "FAF_DXC": b"other"}, pe32=pe32)
            self.assertEqual(check.problems(exe, self.data), [], "pe32" if pe32 else "pe32+")

    def test_crlf_line_ends_from_a_windows_checkout_pass(self):
        # git converts text files only; the texture holds NUL bytes, so it stays as it is.
        windows = {name: data if b"\0" in data else data.replace(b"\n", b"\r\n") for name, data in DATA.items()}
        self.assertEqual(check.problems(program({"SCFA_DATA": carried({**windows, **TEXTURES})}), self.data), [])

    def test_a_missing_or_different_file_fails(self):
        files = {**DATA, **TEXTURES}
        del files["effects/water_hd.fx"]
        files["lua/options/options.lua"] = b"-- an older hook\n"
        self.assertEqual(
            check.problems(program({"SCFA_DATA": carried(files)}), self.data),
            ["lacks effects/water_hd.fx", "holds another lua/options/options.lua than the commit"],
        )

    def test_no_textures_fails(self):
        self.assertEqual(
            check.problems(program({"SCFA_DATA": carried(DATA)}), self.data),
            ["has no interface textures (textures/ui/)"],
        )

    def test_a_program_without_the_resource_fails(self):
        self.assertEqual(check.problems(program({"FAF_DXC": b"dlls"}), self.data), ["has no SCFA_DATA resource"])
        self.assertEqual(check.problems(b"not a program", self.data), ["not a Windows program"])

    def test_packages(self):
        good = program({"SCFA_DATA": carried({**DATA, **TEXTURES})})

        packages = tempfile.TemporaryDirectory()
        self.addCleanup(packages.cleanup)

        def package(name, files):
            path = os.path.join(packages.name, "scfa-engine" + name)
            with zipfile.ZipFile(path, "w") as z:
                for entry, data in files.items():
                    z.writestr(entry, data)
            return path

        ok = package("-ok.zip", {"main_x64.exe": good, "server_x64.exe": good, "scfa-lua.nx2": b"PK", "INSTALL.txt": b""})
        self.assertEqual(check.check(ok, self.data), [(ok + ":main_x64.exe", []), (ok + ":server_x64.exe", [])])
        bare = package("-bare.zip", {"main_x64.exe": good, "server_x64.exe": program({"FAF_DXC": b"dlls"})})
        self.assertEqual(check.check(bare, self.data)[1], (bare + ":server_x64.exe", ["has no SCFA_DATA resource"]))
        loose = package("-loose.zip", {"main.exe": good, "scfa/lua/options/options.lua": b"", "scfa-ui.nx2": b"PK"})
        self.assertEqual(
            check.check(loose, self.data),
            [(loose, ["carries scfa-ui.nx2, scfa/ next to the exe"]), (loose + ":main.exe", [])],
        )
        empty = package("-empty.zip", {"INSTALL.txt": b""})
        self.assertEqual(check.check(empty, self.data), [(empty, ["has no main_x64.exe or main.exe"])])
        self.assertEqual(check.main(["--data", self.data, ok]), 0)
        self.assertEqual(check.main(["--data", self.data, ok, empty]), 1)


if __name__ == "__main__":
    unittest.main()
