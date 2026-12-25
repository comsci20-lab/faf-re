#!/bin/sh
# Double-click in Finder: `scfa debug release`, documented in cmake/launch/commands/debug.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" debug release "$@"
