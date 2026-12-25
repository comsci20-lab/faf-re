// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/ScfaTrySettings.cmake: the one implementation of Shape. The library is linked without any other, so what a
// compiler calls for a function without a body is here too.
#include "Shape.h"

#if defined(_WIN32)
extern "C" int _purecall();
extern "C" int _purecall()
{
  return 0;
}
#else
extern "C" void __cxa_pure_virtual();
extern "C" void __cxa_pure_virtual() {}
#endif

namespace
{
  struct Square final : Shape
  {
    int Corners(int more) const override;
  };

  int Square::Corners(
    const int more
  ) const
  {
    return more * 7 + 1;
  }

  const Square square;
} // namespace

TRY_EXPORT const Shape* TryMake();
TRY_EXPORT const Shape* TryMake()
{
  return &square;
}
