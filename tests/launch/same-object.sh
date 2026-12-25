#!/bin/sh
# Compiles one source twice: from its files, and through cmake/ScfaPreprocess.sh and cmake/ScfaCompile.sh, as ccache
# does. Prints whether the objects are the same and whether ccache may keep it. The objects go through pipes, so nothing
# is written. CompilerCacheRules.cpp runs it in the build folder with the options of the build.
#   SCFA_COMPILE_FILES=<list of files> sh tests/launch/same-object.sh <compiler> <option>... <source>
# shellcheck disable=SC2312 # the statuses go into the digests

here=$(cd "${0%/*}" && pwd) || exit
for source; do :; done
SCFA_COMPILE_CCACHE=$here/compile.sh # it only makes the digest
export SCFA_COMPILE_CCACHE

# digest_of <program> <argument>...: a digest of the object that the program writes to /dev/fd/9, and its status.
digest_of() {
  {
    "$@" 9>&1 > /dev/null
    echo "status $?"
  } | cksum
}
nothing=$(true | cksum)
failed=$({ echo "status 1"; } | cksum)

# All options but the source, which comes last, after the object.
left=$(($# - 1))
while [ "$left" -gt 0 ]; do
  set -- "$@" "$1"
  shift
  left=$((left - 1))
done
shift

named=$(SCFA_COMPILE_TEXT=/dev/null sh "$here/../../cmake/ScfaPreprocess.sh" "$@" -E "$source" 2> /dev/null)
files=$(digest_of "$@" -o /dev/fd/9 -c "$source")
text=$(
  echo "$named" | SCFA_COMPILE_TEXT=/dev/stdin digest_of sh "$here/../../cmake/ScfaCompile.sh" "$@" \
    -MD -MF /dev/null -MT object -o /dev/fd/9 -c "$source"
)
case $files in "$nothing" | "$failed")
  echo "the compiler fails"; exit
  ;;
*) ;;
esac
[ "$files" = "$text" ] && echo "the same object" || echo "another object, or not kept"
