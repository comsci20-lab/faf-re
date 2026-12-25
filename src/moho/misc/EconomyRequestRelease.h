// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Takes what an economy request was granted, and frees a request, for the tasks that hold one.

#include "moho/misc/CEconomyEvent.h"

namespace moho
{
  [[nodiscard]] inline moho::SEconValue TakeGrantedResourcesAndReset(
    moho::CEconRequest* const request
  ) noexcept
  {
    moho::SEconValue out{};
    out.energy = request->mGranted.energy;
    out.mass = request->mGranted.mass;
    request->mGranted.energy = 0.0f;
    request->mGranted.mass = 0.0f;
    return out;
  }

  inline void DestroyEconomyRequestPointer(
    moho::CEconRequest*& request
  )
  {
    if (request == nullptr) {
      return;
    }

    request->mNode.ListUnlink();
    delete request;
    request = nullptr;
  }
} // namespace moho
