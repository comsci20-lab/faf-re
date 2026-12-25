#!/bin/sh
# Starts a program and samples all its threads until it ends, with Linux's own sampler: man perf-record.
#
#   tools/perf/perf.sh <report> <program> [arguments...]
#
# The report lists the functions by the time they took, for all threads of one name together. It has no callers: the
# release build keeps no frame pointers, and without them perf would store a copy of the stack with every sample.
# The exit status is the program's; 1 when the program ended well and there is no report.
#
# 100 times a second, as tools/perf/sample.sh does on macOS. The samples go through a pipe and are counted in memory,
# one number for each function: in a file they would grow as long as the program runs.
set -u
usage="usage: perf.sh <report> <program> [arguments...]"
report=${1:?$usage}
: "${2:?$usage}"
shift
mkdir -p "$(dirname "$report")"
rm -f "$report"

# Ctrl+C ends the program; this script stays for its report. A subshell needs the trap again, and the reader a session of
# its own: perf ends without a report on Ctrl+C. When the reader fails, cat takes the rest, so that the program goes on.
trap : INT
# shellcheck disable=SC2312 # the status of perf goes past the pipe, and the reader deals with its own
status=$(
  trap : INT
  exec 4>&1
  {
    trap : INT
    perf record --quiet --freq 100 --output - -- "$@" 4>&-
    echo $? >&4
  } |
    {
      trap : INT
      exec 4>&-
      setsid --wait perf report --input - --stdio --sort comm,dso,symbol > "$report" ||
        {
          cat > /dev/null
          rm -f "$report"
        }
    }
)
if [ -s "$report" ]; then
  echo "The samples: $report"
else
  rm -f "$report"
  echo "perf.sh: no samples of $1; the lines above say why, or it ended at once." \
    "\`./scfa health\` looks for the cause" >&2
  [ "${status:-1}" -ne 0 ] || status=1
fi
exit "${status:-1}"
