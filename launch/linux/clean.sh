#!/bin/sh
# For a file manager that runs scripts: `scfa clean`, documented in cmake/launch/commands/clean.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" clean "$@"
