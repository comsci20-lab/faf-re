#!/bin/sh
# Double-click in Finder: `scfa test release replays`, documented in cmake/launch/commands/test/replays.cmake.
file=$(readlink -f "$0") || exit
exec sh "${file%/*}/../double-click.sh" test release replays "$@"
