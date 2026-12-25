#!/bin/sh
# Double-click in Finder: `scfa hooks`, documented in cmake/launch/commands/hooks.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" hooks "$@"
