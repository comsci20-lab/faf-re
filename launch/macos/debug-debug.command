#!/bin/sh
# Double-click in Finder: `scfa debug debug`, documented in cmake/launch/commands/debug.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" debug debug "$@"
