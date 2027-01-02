#!/usr/bin/env bash
# Checks that the Linux download loads on the distributions it is for, each in its plain container
# image (issue #394): the oldest it supports and current releases and rolling
# distributions. Needs Docker; the nightly runs it on the runner after the Linux build.
#
#   tools/release/linux/check-package.sh <scfa-engine-*-linux-<x64|arm64>.tar.gz> [image...]
#
# In each image `ldd -r` must resolve every library and symbol of ForgedAlliance, its server and the DXC
# libraries (a weak version glibc lacks is fine: libfaf-glibc-compat.so has those functions), and
# scfa-launch must run. Libraries the engine opens only while it runs (Vulkan, X11 or Wayland, audio)
# are not checked: those come from the desktop. The picture that setup's menu and desktop entries
# name must be in the package. Run it on a computer with the package's processor.
set -euo pipefail

tarball="$1"
shift
images=("$@")
machine=$(uname -m)
if [ ${#images[@]} -eq 0 ]; then
  # LINUX image, IMAGE server and each IMAGE linux-check-* of the file of versions.
  tools="$(dirname "$0")/../../../cmake/settings/tools.cmake"
  names=$(sed -nE 's/^(scfa_tool\(LINUX image|scfa_image\((server|linux-check-[a-z]+)) RELEASE ([^ ]+)$/\3/p' "$tools")
  while read -r image; do images+=("$image"); done <<< "$names"
  [ ${#images[@]} -ge 7 ] || {
    echo "check-package: $tools names only ${#images[@]} images" >&2; exit 2
  }
  if [ "$machine" == aarch64 ]; then # Arch Linux is for x64 only
    everywhere=()
    for image in "${images[@]}"; do [[ $image == archlinux:* ]] || everywhere+=("$image"); done
    images=("${everywhere[@]}")
  fi
fi
[ -f "$tarball" ] || { echo "check-package: no such file: $tarball" >&2; exit 2; }

# Unpacked here, as not every image has tar.
unpack="$(mktemp -d)"
trap 'rm -rf "$unpack"' EXIT
tar -xzf "$tarball" -C "$unpack"
chmod 0755 "$unpack"

failed=0
if [ ! -s "$unpack/scfa-re.png" ]; then
  echo "check-package: FAILED: scfa-re.png, the picture of setup's entries, is missing" >&2
  failed=1
fi
if [ ! -s "$unpack/scfa-ui.nx2" ]; then
  echo "check-package: FAILED: scfa-ui.nx2, the interface's typeface and logo, is missing" >&2
  failed=1
fi
if ! grep -qxE '[0-9]+ [0-9]+' "$unpack/faf-game-versions"; then
  echo "check-package: FAILED: faf-game-versions, by which FAF's client starts the engine, is not two numbers" >&2
  failed=1
fi
libraries="libdxil.so libdxcompiler.so"
if [ "$machine" == aarch64 ]; then libraries=libdxcompiler.so; fi # built from its source
for image in "${images[@]}"; do
  echo "--- $image"
  # MSYS (Git Bash) would rewrite the container paths into Windows ones.
  if ! MSYS_NO_PATHCONV=1 docker run --rm -e "LIBRARIES=$libraries" -v "$unpack:/pkg:ro" "$image" sh -c '
      set -e
      dir=/pkg
      for f in ForgedAlliance server; do
        [ -x "$dir/$f" ] || { echo "$f missing or not executable"; exit 1; }
      done
      ldd --version 2>&1 | head -n 1
      for f in ForgedAlliance server $LIBRARIES; do
        f="$dir/$f"
        [ -f "$f" ] || { echo "$f is missing"; exit 1; }
        problems=$(ldd -r "$f" 2>&1 | grep -v "weak version" | grep -E "not found|undefined symbol" || true)
        if [ -n "$problems" ]; then
          echo "$problems"
          exit 1
        fi
        echo "$(basename "$f"): every library and symbol resolves"
      done
      "$dir/scfa-launch" --help > /dev/null
      echo "scfa-launch: runs"'; then
    echo "check-package: FAILED on $image" >&2
    failed=1
  fi
done
exit "$failed"
