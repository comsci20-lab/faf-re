#!/bin/sh
# Ends the programs of ours that are left over in WSL: cmake/launch/wsl.cmake starts this there. A run has a mark in its
# environment, which each program that it starts inherits. Nothing is looked for by its name, so nobody else's program is
# meant.
#
#   wsl-programs.sh <mark>   ends each program whose mark begins so, and prints "<number> <name>" of those that ended.
#                            Ends with 1 and names the rest as an error, when one is still there
set -u

marked() { # each number whose program has the mark now
  # shellcheck disable=SC2312 # grep also fails at the programs of others, which it may not read, and when none has the mark
  grep -lz "^SCFA_WSL_RUN=$1" /proc/[0-9]*/environ 2> /dev/null | sed 's#^/proc/\([0-9]*\)/environ$#\1#'
}

send() { # <signal> <mark> <number>...: a number can have gone to another program since, so its mark is looked at again
  signal=$1
  mark=$2
  shift 2
  for id in "$@"; do
    grep -qz "^SCFA_WSL_RUN=$mark" "/proc/$id/environ" 2> /dev/null && kill "-$signal" "$id" 2> /dev/null
  done
}

names() { # <number>...: "<number> <name>" of each program that is there
  for id in "$@"; do
    name=$(cat "/proc/$id/comm" 2> /dev/null) && echo "$id $name"
  done
}

found=$(marked "$1")
[ -n "$found" ] || exit 0
# shellcheck disable=SC2086 # a number each
all=$(names $found)
# shellcheck disable=SC2086 # a number each
send TERM "$1" $found
sleep 2 # to put down what they write
left=$(marked "$1")
if [ -n "$left" ]; then
  # shellcheck disable=SC2086 # a number each
  send KILL "$1" $left
  sleep 1
  left=$(marked "$1")
fi
printf '%s\n' "$all" | while read -r id name; do
  case "
$left
" in
    *"
$id
"*) ;;
    *) echo "$id $name" ;;
  esac
done
[ -n "$left" ] || exit 0
# shellcheck disable=SC2086 # a number each
names $left >&2
exit 1
