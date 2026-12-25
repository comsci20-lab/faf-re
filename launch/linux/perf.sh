#!/bin/sh
# For a file manager that runs scripts: `scfa perf`, documented in cmake/launch/commands/perf.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" perf "$@"
