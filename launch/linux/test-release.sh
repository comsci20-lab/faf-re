#!/bin/sh
# For a file manager that runs scripts: `scfa test release`, documented in cmake/launch/commands/test.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test release "$@"
