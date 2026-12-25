#!/bin/sh
# Double-click in Finder: `scfa check`, documented in cmake/launch/commands/check.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" check "$@"
