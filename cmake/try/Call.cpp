// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/ScfaTrySettings.cmake: a virtual call whose target only the whole program tells. When the linker makes it a
// direct one, it is inlined, and the answer is a constant.
#include "Shape.h"

extern "C" int TryUsed(int number);

TRY_EXPORT const char* TryCall(const Shape* shape, int number);
TRY_EXPORT const char* TryCall(
  const Shape* const shape,
  const int number
)
{
  if (TryUsed(number) == 0) {
    return nullptr;
  }
  const int corners = shape->Corners(6);
  return __builtin_constant_p(corners) ? "scfa-try: direct" : "scfa-try: indirect";
}
