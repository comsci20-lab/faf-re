#!/bin/sh
# Double-click in Finder: `scfa package`, documented in cmake/launch/commands/package.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" package "$@"
