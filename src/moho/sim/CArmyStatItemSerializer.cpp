// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "moho/sim/CArmyStats.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  scfa::RType* gStatItemType = nullptr;
  scfa::RType* gBlueprintStatsType = nullptr;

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
   * Deserializes one `CArmyStatItem` lane by loading `StatItem` base state and
   * the blueprint-weight map payload.
   */
  void CArmyStatItem::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->Read(scfa::CachedLookup<moho::StatItem>(gStatItemType), static_cast<moho::StatItem*>(this), owner);
    archive->Read(scfa::CachedLookup<moho::ArmyBlueprintStatTree>(gBlueprintStatsType), &mBlueprintStats, owner);
  }

  /**
   * Serializes one `CArmyStatItem` lane by saving `StatItem` base state and
   * the blueprint-weight map payload.
   */
  void CArmyStatItem::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->Write(
      scfa::CachedLookup<moho::StatItem>(gStatItemType),
      const_cast<moho::StatItem*>(static_cast<const moho::StatItem*>(this)),
      owner
    );
    archive->Write(scfa::CachedLookup<moho::ArmyBlueprintStatTree>(gBlueprintStatsType), &mBlueprintStats, owner);
  }
} // namespace moho

namespace moho
{
  struct CArmyStatItemSerializer : scfa::SerSaveLoadHelper<CArmyStatItem>
  {};
} // namespace moho

namespace
{
  moho::CArmyStatItemSerializer gCArmyStatItemSerializer;
} // namespace
