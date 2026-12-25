#!/bin/sh
# For a file manager that runs scripts: `scfa profile`, documented in cmake/launch/commands/profile.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" profile "$@"
