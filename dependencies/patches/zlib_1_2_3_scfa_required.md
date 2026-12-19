# FAF zlib 1.2.3 patch

Baseline: the `madler/zlib` submodule at tag `v1.2.3` (`dependencies/zlib-1.2.3`), the upstream tree in its own layout (`zconf.h` and `zlib.h` at the root). `cmake/FafDependencies.cmake` applies the patch at configure time, from inside the dependency tree with `GIT_CEILING_DIRECTORIES` set to its parent and `git -c core.autocrlf=false apply --unsafe-paths --whitespace=nowarn <patch>`. The `-c core.autocrlf=false` matters: Git for Windows sets `core.autocrlf=true` system-wide, which rewrites the line endings of the files a patch creates, and later patches written against the real endings then fail.

Re-cut 2026-10-24 for that layout. The old vendored folder's prebuilt `/MD` `zlib.lib`, `zdll.lib` and `zlib1.dll` are gone.

## Patch scope

| File | Change | Load-bearing? |
|---|---|---|
| `zconf.h` | `HAVE_UNISTD_H` flipped from `0` to `1`, with a `_WIN32` branch including `<io.h>` instead of `<unistd.h>` | **Yes**: every engine file that includes zlib sees it |

Binary-address notes that earlier versions of this patch carried as comments are kept in the recovery archive (`faf-re-archive/dependency-patches-with-provenance/`), not here.

## How zlib is linked

- **x86 and x64**: `cmake/deps/zlib` builds `zlib123` from this tree, `/MT` (issue #406). The shipped x86 exe linked the zlib 1.1.4 that wxWindows built; that library went with wxWindows.
