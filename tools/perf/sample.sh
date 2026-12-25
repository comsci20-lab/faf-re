#!/bin/sh
# Starts a program and samples all its threads until it ends, with macOS's own sampler: man sample.
#
#   tools/perf/sample.sh <report> <program> [arguments...]
#
# The report is a call tree per thread, then under "Sort by top of stack" the functions by the samples they were in.
# The exit status is the program's. When that is 0 and there is no report, it is 1.
#
# Every 10 ms, because the sampler keeps what it saw in memory until the end: with 20 threads it held 42 MB after 50 s
# at 1 ms and 22 MB at 10 ms (Apple M4).
set -u
report=${1:?usage: sample.sh <report> <program> [arguments...]}
shift
mkdir -p "$(dirname "$report")"

# Ctrl+C ends the program; this script stays for its report.
trap : INT

# The program runs in the foreground, so that it keeps the terminal, and sends its process id first: by its name another
# running copy could be sampled. The pipe is open for reading and writing before both sides start, so that neither waits
# for the other to open it.
folder=$(mktemp -d) && mkfifo "$folder/id" && exec 3<> "$folder/id"
opened=$?
rm -rf "$folder"
if [ "$opened" -ne 0 ]; then
  echo "sample.sh: $1 was not started: no pipe in the folder for temporary files, ${TMPDIR:-/tmp}" >&2
  exit 1
fi
rm -f "$report" # of an earlier run
(
  read -r pid <&3
  [ -n "$pid" ] || exit 1
  # Until the shell below has become the program, or is gone.
  while :; do
    command=$(ps -o comm= -p "$pid")
    [ "$command" = "$1" ] && break
    [ -z "$command" ] && exit 1
  done
  # It needs a number of seconds; -mayDie ends it with the program.
  exec sample "$pid" 1000000000 10 -mayDie -file "$report" > /dev/null 2>&1 3>&-
) &
sampler=$!
sh -c 'echo $$ >&3; exec "$@" 3>&-' sh "$@"
status=$?
echo >&3 # an empty id, for a sampler that got none
wait "$sampler"
sampled=$?
if [ "$sampled" -eq 0 ] && [ -s "$report" ]; then
  echo "The samples: $report"
else
  echo "sample.sh: no samples of $1; it ended at once, or macOS did not let \`sample\` read it" >&2
  [ "$status" -ne 0 ] || status=1
fi
exit "$status"
