#!/usr/bin/env python3
"""Added in our engine implementation (dedicated-server plan WPL.13): the scfa_sim objects call no host libm
transcendental outside the reviewed list.

A transcendental from the C library (sin, cos, tan, atan2, exp, log, pow, ...) can round
differently on Windows (UCRT) and Linux (glibc), so the simulation's arithmetic goes through
the engine's own implementations (legacy/math/X87Math). This gate lists every function in the
scfa_sim objects that calls one (nm -u, then objdump relocations) and fails on any pair
(symbol, function) that tests/linux/libm_allowlist.txt does not name. Static initialisers
calling sin/cos are allowed as a class: they are the axis-angle constants of
QuaternionMath.h, whose float results are millions of ulps from any rounding boundary (WPR.57).

Usage: LibmGate.py <allowlist> <object>|@<file with one object per line>...

cmake/ScfaPosix.cmake names the tools in SCFA_NM, SCFA_OBJDUMP and SCFA_CXX (default nm, objdump and clang++), all of
the compiler's own release, and in SCFA_CXX_TARGET the target when it is not the host. A tool has to read every object
it is given: its failure fails the gate. ThinLTO's objects hold LLVM's intermediate code, in which objdump finds no
call, so one that names a transcendental is turned into machine code first. Without that the gate passed on every such
build and had seen nothing. So it also fails when it finds none of the calls that the list allows.
"""
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

NM = os.environ.get("SCFA_NM") or "nm"
OBJDUMP = os.environ.get("SCFA_OBJDUMP") or "objdump"
CXX = os.environ.get("SCFA_CXX") or "clang++"
CXX_TARGET = os.environ.get("SCFA_CXX_TARGET")

TRANSCENDENTALS = {
    "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "exp", "exp2", "expm1", "log", "log2",
    "log10", "log1p", "logb", "pow", "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "cbrt",
    "erf", "erfc", "hypot", "lgamma", "tgamma",
}
TRANSCENDENTALS |= {name + suffix for name in list(TRANSCENDENTALS) for suffix in ("f", "l")}
# sin and cos of one argument, which LLVM merges into one call when math functions don't set errno.
TRANSCENDENTALS |= {"sincos", "sincosf", "sincosl", "__sincos", "__sincosf", "__sincos_stret", "__sincosf_stret"}


def normalized(function):
    """A demangled name with the demanglers' spacing differences removed ("> >" and ">>"), and
    libc++'s inline namespace as Linux and macOS spell it (std::__1; the NDK's is std::__ndk1). A build with a profile
    puts what a function seldom does into a part of its own, `f(int) (.cold)`: it is of the same function."""
    function = re.sub(r" \(\.cold(\.\d+)?\)$", "", function)
    return re.sub(r"\s+(?=>)", "", function).replace("std::__ndk1::", "std::__1::")


def load_allowlist(path):
    allowed = set()
    for line in open(path, encoding="utf-8"):
        line = line.split("#", 1)[0].strip()
        if line:
            symbol, function = line.split(" ", 1)
            allowed.add((symbol, normalized(function.strip())))
    return allowed


# The compiler's own operations, which become a call of the C library only in the machine code: nm does not list them.
INTRINSIC = re.compile(
    rb"llvm\.(?:sin|cos|tan|asin|acos|atan2?|sinh|cosh|tanh|sincos|exp(?:2|10)?|log(?:2|10)?|pow)\.[fv]"
)


def is_bitcode(obj):
    """True for an object of ThinLTO: LLVM's intermediate code, plain or in Apple's wrapper."""
    with open(obj, "rb") as f:
        return f.read(4) in (b"BC\xc0\xde", b"\xde\xc0\x17\x0b")


def names_intrinsic(obj):
    """True when intermediate code names one of the operations in INTRINSIC."""
    with open(obj, "rb") as f:
        return INTRINSIC.search(f.read()) is not None


def is_mach_o(obj):
    """True for a Mach-O object (macOS), whose C symbols carry a leading '_'."""
    with open(obj, "rb") as f:
        return f.read(4) in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe")


def output(command):
    """The standard output of a tool; the gate fails when the tool does."""
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        sys.exit(f"libm gate: {' '.join(command)} exited with {result.returncode}: {result.stderr.strip()}")
    return result.stdout


def mach_o_names(obj):
    """{address: demangled name} of an object's defined symbols, without the assembler's ltmp labels."""
    names = {}
    listing = output([NM, "-n", "--defined-only", "-C", obj])
    for line in listing.splitlines():
        parts = line.split(" ", 2)
        if len(parts) == 3 and not parts[2].startswith("ltmp"):
            names.setdefault(int(parts[0], 16), parts[2][1:] if parts[2].startswith("_") and parts[2][1:2] != "_" else parts[2])
    return names


def calls(obj):
    """(symbol, demangled caller) for every transcendental this object calls."""
    undefined = output([NM, "-u", obj]).split()
    undefined += [name[1:] for name in undefined if name.startswith("_")]  # Mach-O's leading '_'
    named = not TRANSCENDENTALS.isdisjoint(undefined)
    if not is_bitcode(obj):
        return calls_in_machine_code(obj) if named else set()
    if not named and not names_intrinsic(obj):
        return set()
    with tempfile.TemporaryDirectory() as folder:
        machine_code = os.path.join(folder, "machine-code.o")
        target = [f"--target={CXX_TARGET}"] if CXX_TARGET else []
        output([CXX, *target, "-c", "-x", "ir", obj, "-o", machine_code, "-Wno-override-module"])
        return calls_in_machine_code(machine_code)


def calls_in_machine_code(obj):
    """(symbol, demangled caller) for every transcendental that an ELF or Mach-O object calls."""
    mach_o = is_mach_o(obj)
    listing = output([OBJDUMP, "-dr", "--no-show-raw-insn", "-C", obj])
    names = mach_o_names(obj) if mach_o else {}
    found, function, section = set(), "?", ""
    for line in listing.splitlines():
        if line.startswith("Disassembly of section "):
            section = line[len("Disassembly of section "):].rstrip(":")
            continue
        head = re.match(r"^([0-9a-f]+) <(.*)>:$", line)
        if head:
            function = head.group(2)
            if mach_o:
                # Apple's assembler labels each section's start ltmpN; the function there is the
                # symbol at that address, and the static initialisers in __StaticInit have none.
                if function.startswith("ltmp"):
                    function = names.get(int(head.group(1), 16), function)
                if function.startswith("ltmp") and section.endswith("__StaticInit"):
                    function = "_GLOBAL__sub_I_"
                if function.startswith("__GLOBAL__"):
                    function = function[1:]
            continue
        if mach_o:
            # ARM64: a call is BRANCH26; an address taken goes through the GOT.
            reloc = re.search(r"ARM64_RELOC_(?:BRANCH26|GOT_LOAD_PAGE21|GOT_LOAD_PAGEOFF12)\s+_(\w+)", line)
        else:
            # ELF: x86-64's calls and GOT loads; AArch64's (Android) calls, tail calls and GOT loads.
            reloc = re.search(
                r"R_(?:X86_64_(?:PLT32|PC32|GOTPCREL\w*)|AARCH64_(?:CALL26|JUMP26|ADR_GOT_PAGE|LD64_GOT_LO12_NC))"
                r"\s+(\w+)(?:[-+]0x[0-9a-f]+)?$",
                line,
            )
        if reloc and reloc.group(1) in TRANSCENDENTALS:
            found.add((reloc.group(1), normalized(function)))
    return found


def objects(arguments):
    """The object paths, with each @<file> argument replaced by the lines of that file."""
    for argument in arguments:
        if argument.startswith("@"):
            with open(argument[1:], encoding="utf-8") as listing:
                yield from (line.strip() for line in listing if line.strip())
        else:
            yield argument


def main():
    if {normalized(name) for name in ("f(int)", "f(int) (.cold)", "f(int) (.cold.1)")} != {"f(int)"}:
        sys.exit("libm gate: the part of a function that seldom runs counts as another function")
    allowed = load_allowlist(sys.argv[1])
    unexpected = []
    paths = list(objects(sys.argv[2:]))
    with ThreadPoolExecutor(os.cpu_count()) as pool:  # each thread waits for the tools of one object
        found = list(pool.map(calls, paths))
    for obj, pairs in zip(paths, found, strict=True):
        for symbol, function in sorted(pairs):
            if function.startswith("_GLOBAL__sub_I_") and symbol in ("sin", "cos", "sincos", "__sincos_stret"):
                continue
            if (symbol, function) not in allowed:
                unexpected.append(f"{symbol} {function}    ({obj})")
    if not any(allowed.intersection(pairs) for pairs in found):
        sys.exit(f"libm gate: not one reviewed call is in these {len(paths)} objects, so the gate cannot read them")
    if unexpected:
        print("libm gate: transcendental calls not in tests/linux/libm_allowlist.txt:")
        for line in unexpected:
            print("  " + line)
        return 1
    print(f"libm gate: {len(paths)} objects, no unreviewed transcendental call")
    return 0


if __name__ == "__main__":
    sys.exit(main())
