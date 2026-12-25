#!/bin/sh
# For a file manager that runs scripts: `scfa package`, documented in cmake/launch/commands/package.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" package "$@"
