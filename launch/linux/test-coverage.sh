#!/bin/sh
# For a file manager that runs scripts: `scfa test coverage`, documented in cmake/launch/commands/test/coverage.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test coverage "$@"
