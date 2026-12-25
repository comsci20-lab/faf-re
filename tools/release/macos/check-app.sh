#!/bin/bash
# Fails when the Mac app would not start on another Mac: a program or library in it is for a newer macOS or another
# processor than the app, or looks for a library where only the computer has one that built it. Then it starts the
# programs that open no window.
#
#   tools/release/macos/check-app.sh <app> <oldest macOS>
set -euo pipefail
usage="usage: check-app.sh <app> <oldest macOS>"
app=${1:?$usage}
oldest=${2:?$usage}
files=$(find "$app" -type f)
count=0
wrong=0
while IFS= read -r file; do
  kind=$(file -b "$file")
  case "$kind" in
    Mach-O*) ;;
    *) continue ;;
  esac
  count=$((count + 1))
  architectures=$(xcrun lipo -archs "$file")
  if [ "$architectures" != arm64 ]; then
    echo "check-app: ${file#"$app"/} is for $architectures, and the app is for arm64 alone" >&2
    wrong=1
  fi
  loads=$(xcrun otool -l "$file")
  places=$(awk '$1 == "cmd" { rpath = $2 == "LC_RPATH" } rpath && $1 == "path" { print $2 }' <<< "$loads")
  while IFS= read -r place; do # where it looks for its libraries
    case "$place" in
      '' | @executable_path | @executable_path/* | @loader_path | @loader_path/*) ;;
      *)
        echo "check-app: ${file#"$app"/} looks for libraries in $place, which other Macs do not have" >&2
        wrong=1
        ;;
    esac
  done <<< "$places"
  needs=$(sed -n 's/^ *minos //p' <<< "$loads")
  while IFS= read -r version; do # one for each processor
    versions=$(sort -V <<< "$version"$'\n'"$oldest")
    if [ -z "$version" ] || [ "${versions##*$'\n'}" != "$oldest" ]; then
      echo "check-app: ${file#"$app"/} needs macOS ${version:-(not said)}, and the app is for $oldest" >&2
      wrong=1
    fi
  done <<< "$needs"
  libraries=$(xcrun otool -L "$file")
  while IFS= read -r library; do
    library=${library#"${library%%[![:space:]]*}"}
    case "$library" in
      *:) ;; # the file's own name
      /usr/lib/* | /System/Library/* | @rpath/* | @executable_path/* | @loader_path/*) ;;
      *)
        echo "check-app: ${file#"$app"/} needs ${library% (*}, which other Macs do not have" >&2
        wrong=1
        ;;
    esac
  done <<< "$libraries"
done <<< "$files"
if [ "$count" == 0 ]; then
  echo "check-app: there is no program in $app" >&2
  wrong=1
fi
for program in server scfa-re-setup; do
  file=$app/Contents/MacOS/$program
  if [ ! -e "$file" ] && [ "$program" == server ]; then
    continue # an app made without it
  fi
  answer=$("$file" --help 2>&1) || true # they end with a status of their own; what counts is that they answer
  if [[ "$answer" != *[Uu]sage:* ]]; then
    echo "check-app: $program does not start: ${answer:-no answer}" >&2
    wrong=1
  fi
done
[ "$wrong" == 0 ] || exit 1
echo "check-app: $count programs and libraries start on macOS $oldest"
