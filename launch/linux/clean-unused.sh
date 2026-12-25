#!/bin/sh
# For a file manager that runs scripts: `scfa clean unused`, documented in cmake/launch/commands/clean/unused.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" clean unused "$@"
