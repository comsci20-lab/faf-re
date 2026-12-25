#!/bin/sh
# For a file manager that runs scripts: `scfa update`, documented in cmake/launch/commands/update.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" update "$@"
