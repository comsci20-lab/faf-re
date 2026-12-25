#!/bin/sh
# linux-terminal.sh <program> [arguments...]: runs a program on a terminal of its own, and ends with its status.
# Without a terminal here it starts the program as it is: script(1) passes the end of the input on once, and a debugger
# that is still starting misses it and waits for ever.
[ -t 0 ] || exec "$@"

# script takes one line for a shell, so every word is quoted. That shell is always sh: the user's own may read quotes in
# another way.
line='exec'
for word; do
  quoted=$(printf %sx "$word" | sed "s/'/'\\\\''/g") # the x keeps line ends at the end, which $() takes away
  line="$line '${quoted%x}'"
done
SHELL=/bin/sh exec script --quiet --return --command "$line" /dev/null
