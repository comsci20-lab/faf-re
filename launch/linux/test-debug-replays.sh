#!/bin/sh
# For a file manager that runs scripts: `scfa test debug replays`, documented in cmake/launch/commands/test/replays.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test debug replays "$@"
