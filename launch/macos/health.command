#!/bin/sh
# Double-click in Finder: `scfa health`, documented in cmake/launch/commands/health.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" health "$@"
