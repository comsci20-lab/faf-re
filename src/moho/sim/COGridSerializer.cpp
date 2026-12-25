// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/sim/COGrid.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
} // namespace

namespace moho
{
} // namespace moho

namespace
{
} // namespace

namespace moho
{
  /**
   * Inlined into `scfa::SerSaveLoadHelper<COGrid>::Deserialize`.
   */
  void COGrid::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    scfa::RRef selfRef{};
    selfRef = scfa::MakeRRef<moho::COGrid>(this);
    archive->TrackPointer(selfRef);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<COGrid>::Serialize`.
   */
  void COGrid::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    scfa::RRef selfRef{};
    selfRef = scfa::MakeRRef<moho::COGrid>(this);
    archive->PreCreatedPtr(selfRef);
  }
} // namespace moho

namespace moho
{
  struct COGridSerializer : scfa::SerSaveLoadHelper<COGrid>
  {};
} // namespace moho

namespace
{
  moho::COGridSerializer gCOGridSerializer;
} // namespace
