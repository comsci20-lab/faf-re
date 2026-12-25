#!/bin/sh
# For a file manager that runs scripts: `scfa format`, documented in cmake/launch/commands/format.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" format "$@"
