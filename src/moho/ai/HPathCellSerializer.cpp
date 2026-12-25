// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/CAiPathFinder.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
} // namespace

namespace moho
{

  /**
   * Inlined into `scfa::SerSaveLoadHelper<HPathCell>::Deserialize`.
   */
  void HPathCell::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    static_assert(
      sizeof(moho::HPathCell) == sizeof(unsigned int), "HPathCell must pack to one unsigned int for archive I/O"
    );

    unsigned int packed = 0;
    archive->ReadUInt(&packed);
    *this = std::bit_cast<moho::HPathCell>(packed);
  }

  /**
   * Inlined into `scfa::SerSaveLoadHelper<HPathCell>::Serialize`.
   */
  void HPathCell::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteUInt(std::bit_cast<unsigned int>(*this));
  }
} // namespace moho

namespace moho
{
  struct HPathCellSerializer : scfa::SerSaveLoadHelper<HPathCell>
  {};
} // namespace moho

namespace
{
  moho::HPathCellSerializer gHPathCellSerializer;
} // namespace
