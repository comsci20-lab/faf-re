#!/bin/sh
# Compiles a source through ccache, so that an object in the cache is always of the text that names it, and a cache that
# cannot be used stops no build.
#
# ccache reads the files twice: it names the object after what the preprocessor prints, and then the compiler makes it.
# A header saved in between would leave the object of its new text under the name of the old one, for every checkout.
# ccache looks for such files by their times, and only from 0.1 s after its start on:
# https://github.com/ccache/ccache/blob/v4.14.4/src/ccache/ccache.cpp#L1294-L1339
#
# GUARDED(sim-parity): the compiler gets the very text whose digest names the object, and can open no other file.
#   Why: no reading of the files stands between the name and the object, so there is no moment in which a save, a clock
#     that was set back or a file with an old time could part them. In the simulation such an object is a desync.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#a-file-that-is-saved-during-a-compile
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/CompilerCacheRules.cpp
#   To change it: show that the objects of all sources stay the same, and that no file is read beside the text.
#
# The launcher of the compilers (ScfaCompilerCache.cmake):
#   ScfaCompile.sh <build folder> <list of files> <ccache> <setting>=<value>... <compiler> <option>...
# When ccache has no such object, it starts this file again in the place of the compiler:
#   ScfaCompile.sh <compiler> <option>... <source>

# as_reader <compiler> <option>...: prints the source with all that it includes, and writes the list of files.
as_reader() {
  left=$#
  while [ "$left" -gt 0 ]; do
    case $1 in
      -c) ;;
      -o) shift && left=$((left - 1)) ;;
      *) set -- "$@" "$1" ;;
    esac
    shift
    left=$((left - 1))
  done
  "$@" -E 2> /dev/null # the compiler says the same of the text
}

# as_compiler <compiler> <option>... <source>: compiles the text from the standard input under the name of the source.
as_compiler() {
  left=$(($# - 1))
  while [ "$left" -gt 0 ]; do
    case $1 in
      -c | -MD | -MMD | -MP) ;;
      -MF | -MT | -MQ | -include) shift && left=$((left - 1)) ;; # what is included is in the text
      *) set -- "$@" "$1" ;;
    esac
    shift
    left=$((left - 1))
  done
  source=$1
  shift
  case $source in
    *.c) language=c ;;
    *.m) language=objective-c ;;
    *.mm) language=objective-c++ ;;
    *.cpp | *.cc | *.cxx) language=c++ ;;
    *) return 1 ;;
  esac
  # A file that is not on the list does not exist for the compiler, so #embed and the like fail.
  "$@" -Xclang -ivfsoverlay -Xclang "$SCFA_COMPILE_FILES" -Xclang -main-file-name -Xclang "$source" -x "$language" -c -
}

# through_ccache <setting>=<value>... <compiler> <option>... <source>
through_ccache() {
  left=$#
  while [ "$left" -gt 0 ]; do
    # ccache refuses this option, as it does not read the file, whose name says what is in it (ScfaApplySettings.cmake).
    case $1 in -fprofile-remapping-file=*) set -- "$@" --ccache-skip ;; *) ;; esac
    # ccache counts the folder of a profile, so each checkout would compile everything again. From the build folder on,
    # where the compiler runs, the name is the same in all of them, and it says what is in the file.
    case $1 in
      -fprofile-use="$PWD"/pgo/profile-*) set -- "$@" "-fprofile-use=${1#"-fprofile-use=$PWD/"}" ;;
      *) set -- "$@" "$1" ;;
    esac
    shift
    left=$((left - 1))
  done
  "$SCFA_COMPILE_CCACHE" "$@"
}

if [ -n "$SCFA_COMPILE_TEXT" ]; then # in the place of the compiler
  read -r named < "$SCFA_COMPILE_TEXT" || exit
  # The text goes to three readers at once: the compiler, the digest and the search for .incbin and .include, with which
  # the assembler reads a file past the list. Each one takes the text to its end: for clang a closed pipe is a
  # crash, and it writes the source and a report about it.
  # shellcheck disable=SC2312 # each status is an answer
  answers=$(
    exec 3>&1
    {
      {
        {
          as_reader "$@" 3>&- 4>&- 5>&-
          echo "read=$?" >&3
        } |
          {
            tee /dev/fd/4 /dev/fd/5
            echo "passed-on=$?" >&3
          } |
          {
            said=$(as_compiler "$@" 2>&1 3>&- 4>&- 5>&-)
            status=$?
            echo "compiled=$status" >&3
            cat > /dev/null
            [ "$status" != 0 ] || [ -z "$said" ] || printf '%s\n' "$said" >&2
          }
      } 4>&1 | {
        "$SCFA_COMPILE_CCACHE" --hash-file - >&3
        cat > /dev/null
      }
    } 5>&1 | {
      LC_ALL=C grep -qE '\.inc(bin|lude)([^A-Za-z0-9_]|$)'
      echo "embeds=$?" >&3
      cat > /dev/null
    }
  )
  # ccache keeps nothing of a command that fails.
  for wanted in read=0 passed-on=0 compiled=0 embeds=1 "$named"; do
    case "
$answers
" in
      *"
$wanted
"*) ;;
      *) exit 1 ;;
    esac
  done
  exit 0
fi

object="" list="" previous="" profile=""
for argument; do
  case $previous in
    -o) object=$argument ;;
    -MF) list=$argument ;;
    *) ;;
  esac
  case $argument in -fprofile-use=* | -fprofile-instr-use=*) profile=${argument#*=} ;; *) ;; esac
  previous=$argument
done

PWD=$1 SCFA_COMPILE_FILES=$2 SCFA_COMPILE_CCACHE=$3
export PWD SCFA_COMPILE_FILES SCFA_COMPILE_CCACHE
shift 3
# Without the cache: what is no compile of one source; with one of the variables that change an object and are in no
# command; and for a report of the coverage, whose regions clang counts in the lines of the text and not of the source.
case " $* " in *" -fcoverage-mapping "*) object="" ;; *) ;; esac
# Also with a profile that somebody may write to: the one of ScfaPgoNames.cmake is never written again.
case $profile in "" | "$PWD"/pgo/profile-*.profdata) ;; *) object="" ;; esac
if [ -n "$object" ] && [ -n "$list" ] &&
  [ -z "$CCC_OVERRIDE_OPTIONS$RC_DEBUG_OPTIONS$RC_DEBUG_PREFIX_MAP$CCACHE_DISABLE" ]; then
  export SCFA_COMPILE_TEXT="$object.text"
  : > "$SCFA_COMPILE_TEXT" || exit # no digest of an earlier compile
  # ccache looks for these programs in path, so that all may have spaces in their folders.
  through_ccache "prefix_command=${0##*/}" prefix_command_cpp=ScfaPreprocess.sh "path=${0%/*}" "$@" && exit
  unset SCFA_COMPILE_TEXT
fi
# The compiler itself has the last word, on a source with a mistake too: it reads the files as they are now.
while case $1 in *=*) ;; *) false ;; esac; do
  shift
done
exec "$@"
