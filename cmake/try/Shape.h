// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// For cmake/ScfaTrySettings.cmake: a class with one implementation, which another file has.
#pragma once

#if defined(_WIN32)
#define TRY_EXPORT extern "C" __declspec(dllexport)
#else
#define TRY_EXPORT extern "C" __attribute__((visibility("default")))
#endif

struct Shape
{
  virtual int Corners(int more) const = 0;

protected:
  ~Shape() = default;
};
