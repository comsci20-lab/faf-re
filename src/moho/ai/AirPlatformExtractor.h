// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class AirPlatformExtractor
  {
  public:
    virtual ~AirPlatformExtractor() = default;

    /**
     * Reads interpolated entity position and writes a 4-float payload
     * `{x, y, z, range}` when the platform has a valid positive range.
     */
    virtual bool Extract(float* outPosRange, void* userEntity, float alpha);
  };
} // namespace moho
