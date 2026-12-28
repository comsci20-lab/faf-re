// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #720): a hidden program the game starts (its simulating program, a replay's
// keyframe preparer) ends with the game, also when the game is killed (platform/posix/SystemPosix.h ExitWithParent).

#include <gtest/gtest.h>

#include <csignal>

#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include "platform/posix/SystemPosix.h"

TEST(
  ExitWithParent,
  AProgramEndsWhenTheOneThatStartedItIsKilled
)
{
  int alive[2] = {-1, -1}; // the program holds its writing end, so it reads as closed once the program is gone
  int ready[2] = {-1, -1};
  ASSERT_EQ(::pipe(alive), 0);
  ASSERT_EQ(::pipe(ready), 0);
  const pid_t game = ::fork();
  ASSERT_GE(game, 0);
  if (game == 0) {
    const pid_t self = ::getpid();
    const pid_t program = ::fork();
    if (program == 0) {
      platform::posix::ExitWithParent(static_cast<int>(self));
      (void)!::write(ready[1], "r", 1);
      (void)::sleep(60); // ended long before, else the test has failed by now
      ::_exit(1);
    }
    char byte = 0;
    (void)!::read(ready[0], &byte, 1);
    (void)::kill(self, SIGKILL);
    ::_exit(1);
  }
  (void)::close(alive[1]);
  (void)::close(ready[1]);
  int status = 0;
  ASSERT_EQ(::waitpid(game, &status, 0), game);
  EXPECT_TRUE(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
  pollfd watch{alive[0], POLLIN, 0};
  EXPECT_EQ(::poll(&watch, 1, 10'000), 1) << "the program still runs 10 s after its parent was killed";
  (void)::close(alive[0]);
  (void)::close(ready[0]);
}
