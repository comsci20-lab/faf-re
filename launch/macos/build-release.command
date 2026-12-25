#!/bin/sh
# Double-click in Finder: `scfa build release`, documented in cmake/launch/commands/build.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" build release "$@"
