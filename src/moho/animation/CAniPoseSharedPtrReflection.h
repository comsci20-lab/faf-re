// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "scfa/core/reflection/RSharedPointerType.h"

namespace moho
{
  class CAniPose;
}

namespace scfa
{
  /**
   * Builds the `RSharedPointerType<moho::CAniPose>` object, whose constructor
   * preregisters it for `boost::shared_ptr<moho::CAniPose>`.
   */
  [[nodiscard]] scfa::RType* preregister_SharedPtrCAniPoseTypeStartup();
} // namespace scfa
