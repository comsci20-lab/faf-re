#!/bin/sh
# linux-programs.sh <folder> [BUILDS]: prints "<name> (process <number>)" of a program that runs from <folder>, a full path
# without links, or that builds or tests in it. It prints nothing when there is none, and fails when /proc does not
# tell. With BUILDS only what builds or tests there counts.
folder=$1
builds=${2-}

# For each process whose links this user may read: "... /proc/<number>/exe -> <program>", or cwd and its folder. ls ends
# with an error for the others. Every ls has these lines; the -printf of find is GNU's alone.
links=$(LC_ALL=C ls -l /proc/[0-9]*/exe /proc/[0-9]*/cwd 2> /dev/null)
case $links in *" -> "*) ;; *) exit 1 ;; esac

found() { # <path below /proc/<number>>
  process=${1#/proc/}
  process=${process%%/*}
  name=
  read -r name 2> /dev/null < "/proc/$process/comm"
}

while read -r link; do
  case "$link/" in *" -> $folder/"*) ;; *) continue ;; esac
  link=${link%% -> *}
  found "/proc/${link##*/proc/}"
  case "$link $name" in
    *\ ninja | *\ make | *\ ctest) ;;
    */exe\ *) [ -z "$builds" ] || continue ;;
    *) continue ;; # a terminal that stands in the folder
  esac
  echo "$name (process $process)"
  exit
done << END
$links
END

[ -z "$builds" ] || exit 0
# Another user's process, root's too, shows only its command. A null character ends each word, which `read` leaves out.
for file in /proc/[0-9]*/cmdline; do
  command=
  read -r command 2> /dev/null < "$file"
  case $command in
    "$folder"/*)
      found "$file"
      echo "$name (process $process), which another user started"
      exit
      ;;
    *) ;;
  esac
done
exit 0
