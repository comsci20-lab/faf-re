#!/bin/sh
# For a file manager that runs scripts: `scfa test races`, documented in cmake/launch/commands/test/races.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test races "$@"
