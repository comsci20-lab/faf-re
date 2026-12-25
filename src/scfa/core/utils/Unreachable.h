// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <cstdlib>
#include <utility>

// Added in our engine implementation: the C++23 counterpart of SCFA_ASSERT_UNREACHABLE (scfa/core/utils/Global.h), for
// a point no input can reach, such as the end of a switch that returns for every value of an enum the engine produces
// itself. SCFA_ASSERT_UNREACHABLE reports and carries on; this one tells the compiler the point is never reached
// (std::unreachable), so release builds drop the dead path. Builds without NDEBUG print where it was reached and abort.
// Never use it where the value can come from a replay, the network, Lua or a file. It has its own header with no
// dependencies, so any target can use it.
#if defined(NDEBUG)
#define SCFA_UNREACHABLE(...) std::unreachable()
#else
#define SCFA_UNREACHABLE(...)                                                                                          \
  (std::fprintf(stderr, "Reached the unreachable: %s(%d)\n", __FILE__, __LINE__), std::abort())
#endif
