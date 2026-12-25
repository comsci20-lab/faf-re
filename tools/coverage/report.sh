#!/bin/bash
# Line coverage of src/ by the GoogleTest suites, from a SCFA_COVERAGE build (cmake/settings/diagnose.cmake).
#
#   cmake --preset clang-x64-release-coverage            (Linux: linux-clang-x64-release-coverage)
#   cmake --build --preset clang-x64-release-coverage --target scfa_tests
#   tools/coverage/report.sh build/clang-x64-release-coverage [out folder] [ctest arguments...]
#
# Runs ctest with the counters on, merges them, and writes to the out folder (default
# tmp/coverage): summary.txt (llvm-cov's per-file table), folders.txt (per src/ folder),
# coverage.json (llvm-cov export, summary only) and html/ (line by line).
# llvm-profdata and llvm-cov come from LLVM_ROOT when it is set, else from the folder of the build's compiler, whose
# counters another release may not read, else from PATH.
#
# Counters from runs ctest doesn't make (the game client watching a replay, say: tests/README.md) come in
# through SCFA_COVERAGE_EXTRA_RAW, a folder of .profraw files merged with ctest's; the game client (main*.exe) then
# counts as an object too. SCFA_COVERAGE_SKIP_CTEST=1 keeps the counters of the out folder's last run instead of
# running ctest again.
set -u
BUILD=${1:?usage: report.sh <build folder> [out folder] [ctest arguments...]}
OUT=${2:-tmp/coverage}
shift $(( $# >= 2 ? 2 : 1 ))
HERE=$(cd "$(dirname "$0")" && pwd)

# shellcheck disable=SC2312 # without its path the programs come from PATH, see tool()
COMPILER=$(sed -n 's/^set(CMAKE_CXX_COMPILER "\(.*\)")$/\1/p' "$BUILD"/CMakeFiles/*/CMakeCXXCompiler.cmake | tail -1)

tool() {
  for name in "$1" "$1-18" "$1.exe"; do
    if [ -n "${LLVM_ROOT:-}" ] && [ -x "$LLVM_ROOT/bin/$name" ]; then
      echo "$LLVM_ROOT/bin/$name"; return
    fi
    if [ -x "$(dirname "$COMPILER")/$name" ]; then
      echo "$(dirname "$COMPILER")/$name"; return
    fi
    if command -v "$name" > /dev/null 2>&1; then
      command -v "$name"; return
    fi
  done
  echo "report.sh: $1 not found; set LLVM_ROOT" >&2
  exit 2
}
PROFDATA=$(tool llvm-profdata) || exit
COV=$(tool llvm-cov) || exit
PYTHON=$(command -v python3 || command -v python)

mkdir -p "$OUT/raw"
# A folder as the programs know it that read its name from a file: a Windows path under Git Bash (pwd -W), else pwd.
folder() { (cd "$1" && { pwd -W 2> /dev/null || pwd; }); }
OUT=$(folder "$OUT")
CTEST_RC=0
if [ "${SCFA_COVERAGE_SKIP_CTEST:-0}" = 1 ]; then
  echo "report.sh: ctest not run; the counters of the last run in $OUT/raw"
else
  # A fresh run: the counters of an earlier one would add up with these.
  find "$OUT/raw" -name '*.profraw' -delete

  # %p: one file per process, as ctest runs one process per test; %m: per instrumented binary.
  LLVM_PROFILE_FILE="$OUT/raw/%p-%m.profraw" ctest --test-dir "$BUILD" --output-on-failure "$@" > "$OUT/ctest.log" 2>&1
  CTEST_RC=$?
  tail -3 "$OUT/ctest.log"
fi

RAW=$(find "$OUT/raw" -name '*.profraw' | wc -l)
[ "$RAW" -gt 0 ] || { echo "report.sh: no counters written; is $BUILD a SCFA_COVERAGE build?"; exit 3; }
PROFILES=("$OUT"/raw/*.profraw)
EXTRA=0
if [ -n "${SCFA_COVERAGE_EXTRA_RAW:-}" ]; then
  SCFA_COVERAGE_EXTRA_RAW=$(folder "$SCFA_COVERAGE_EXTRA_RAW") || exit 3
  for file in "$SCFA_COVERAGE_EXTRA_RAW"/*.profraw; do
    [ -f "$file" ] && PROFILES+=("$file") && EXTRA=$((EXTRA + 1))
  done
  echo "report.sh: $EXTRA counter files from $SCFA_COVERAGE_EXTRA_RAW"
fi
# Both lists grow with the tests, and Windows takes no command line of more than 32,767 characters: LLVM reads them from
# files. "1," is a weight: without one, a comma in a folder's name would end it.
printf '1,%s\n' "${PROFILES[@]}" > "$OUT/profiles.txt"
"$PROFDATA" merge -sparse -input-files="$OUT/profiles.txt" -o "$OUT/merged.profdata" || exit 3

# Every test executable ctest ran, as llvm-cov's objects.
OBJECTS=()
while IFS= read -r exe; do
  exe=${exe%$'\r'}  # a Windows python ends its lines with CR LF
  OBJECTS+=(-object "$exe")
done < <("$PYTHON" "$HERE/test_executables.py" "$BUILD")
[ "${#OBJECTS[@]}" -gt 0 ] || { echo "report.sh: ctest lists no executables"; exit 3; }
# The replay test runs headless as a child process, which writes counters of its own.
for exe in "$BUILD"/src/headless*.exe "$BUILD/headless"; do
  [ -f "$exe" ] && OBJECTS+=(-object "$exe")
done
# The game client, when counters of its runs came in.
if [ "$EXTRA" -gt 0 ]; then
  for exe in "$BUILD"/src/main*.exe; do
    [ -f "$exe" ] && OBJECTS+=(-object "$exe")
  done
fi

printf '"%s"\n' "${OBJECTS[@]}" > "$OUT/objects.txt"

# The source root as llvm-cov spells it. Objects that checkouts share
# name their files without it (cmake/ScfaCompilerCache.cmake), and -compilation-dir puts this checkout before them.
ROOT=$(folder "$HERE/../..")
# Only the engine's own code: no dependencies, tests or generated files. The last are folders of the build folder, whose
# files such an object names from there on, so that they seem to be in the source root.
IGNORE='([\\/](dependencies|tests|build|_deps|tools)[\\/])|([\\/]gtest[\\/])|([\\/]deps-[^\\/]+[\\/])'
IGNORE+="|(^$(printf '%s' "$ROOT" | sed 's/[][\\.*^$+?(){}|]/\\&/g')[\\\\/](deps|generated|online|win32-alias|x87-generated|CMakeFiles)[\\\\/])"
"$COV" report -compilation-dir="$ROOT" -instr-profile "$OUT/merged.profdata" "@$OUT/objects.txt" -ignore-filename-regex="$IGNORE" > "$OUT/summary.txt" || exit 3
"$COV" export -summary-only -compilation-dir="$ROOT" -instr-profile "$OUT/merged.profdata" "@$OUT/objects.txt" -ignore-filename-regex="$IGNORE" > "$OUT/coverage.json" || exit 3
"$COV" show -format=html -output-dir="$OUT/html" -compilation-dir="$ROOT" -instr-profile "$OUT/merged.profdata" "@$OUT/objects.txt" -ignore-filename-regex="$IGNORE" > /dev/null || exit 3
"$PYTHON" "$HERE/folders.py" "$OUT/coverage.json" "$ROOT" > "$OUT/folders.txt" || exit 3

tail -1 "$OUT/summary.txt"
head -25 "$OUT/folders.txt"
echo "RESULT coverage written to $OUT (ctest exit $CTEST_RC, $RAW counter files, $EXTRA extra)"
exit $CTEST_RC
