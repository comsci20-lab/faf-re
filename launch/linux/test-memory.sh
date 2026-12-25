#!/bin/sh
# For a file manager that runs scripts: `scfa test memory`, documented in cmake/launch/commands/test/memory.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test memory "$@"
