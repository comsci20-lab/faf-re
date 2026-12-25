# What the saved points of `test replays --from ...` may take (docs/development/COMMANDS.md, "Saved points"). A person changes either
# with an environment variable of the same name. cmake/launch/stretch.cmake reads them, and nothing else has a limit.

# How many the shared cache keeps for all checkouts of a user; the oldest go first.
#   Why: a point is good only for the program that saved it, so those of older programs are never used again. This many
#   are the points of a search in several games with the last few builds.
set(SCFA_POINTS_KEPT 20)

# Percent of the free disk that the points of one run may write, copies included, and that those in the cache may take.
#   Why a share: what is little on one disk fills another. The rest stays free for the build, the logs and the system.
#   A tenth holds dozens of points where a build has room at all: one takes about 10 MB, and 100 MB while a game starts
#   from it.
set(SCFA_POINTS_SHARE 10)
