#!/bin/sh
# Double-click in Finder: `scfa clean all`, documented in cmake/launch/commands/clean/all.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" clean all "$@"
