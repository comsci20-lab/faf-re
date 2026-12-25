#!/bin/sh
# double-click.sh <command> [arguments]: scfa for the files of launch/<system>/, which a double click runs in
# a window that closes with them. It keeps the window open until Return is pressed, so that the result can be read.
# A double click has no --dry-run: with SCFA_DOUBLE_CLICK set, `clean` waits for Return after its list too.
# Without a terminal nothing waits. The exit status is the command's.
# Those files look for it beside themselves, not beside a link to them, which may be anywhere.
if [ -t 0 ]; then
  export SCFA_DOUBLE_CLICK=1
fi
"$(dirname "$0")/../scfa" "$@"
status=$?
if [ -t 0 ]; then
  if [ "$status" -eq 0 ]; then echo "Done: $*."; else echo "Failed: $* (status $status). The reason is above."; fi
  printf 'Press Return to close. '
  read -r _
fi
exit "$status"
