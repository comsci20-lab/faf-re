#!/bin/sh
# For a file manager that runs scripts: `scfa play debug`, documented in cmake/launch/commands/play.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" play debug "$@"
