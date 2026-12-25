#!/bin/sh
# For a file manager that runs scripts: `scfa debug release`, documented in cmake/launch/commands/debug.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" debug release "$@"
