#!/bin/sh
# For a file manager that runs scripts: `scfa clean cache`, documented in cmake/launch/commands/clean/cache.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" clean cache "$@"
