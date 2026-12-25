// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "moho/sim/CInfluenceMap.h"
#include "moho/sim/CArmyImpl.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/reflection/SerializationError.h"

namespace
{

  scfa::RType* gCArmyImplType = nullptr;
  scfa::RType* gBlipCellMapType = nullptr;
  scfa::RType* gInfluenceGridVectorType = nullptr;

} // namespace

namespace moho
{
} // namespace moho

namespace
{
} // namespace

namespace moho
{
  void CInfluenceMap::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef& /*ownerRef*/
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};

    const scfa::TrackedPointerInfo tracked = scfa::ReadRawPointer(archive, owner);
    mArmy = nullptr;
    if (tracked.object) {
      scfa::RRef source{};
      source.mObj = tracked.object;
      source.mType = tracked.type;
      const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::CachedLookup<moho::CArmyImpl>(gCArmyImplType));
      mArmy = static_cast<moho::CArmyImpl*>(upcast.mObj);
    }

    archive->ReadInt(&mTotal);
    archive->ReadInt(&mWidth);
    archive->ReadInt(&mHeight);
    archive->ReadInt(&mGridSize);
    archive->Read(scfa::CachedLookup<fa::map<std::uint32_t, std::int32_t>>(gBlipCellMapType), &mBlipCells, owner);
    archive->Read(scfa::CachedLookup<fa::vector<moho::InfluenceGrid>>(gInfluenceGridVectorType), &mMapEntries, owner);
    // Cells are looked up by these sizes, so the list has to have as many as they say.
    const bool sized = mTotal <= 0 ? mMapEntries.size() == 0u
                                   : mWidth > 0 && mHeight > 0 && mGridSize > 0 &&
        static_cast<std::int64_t>(mWidth) * mHeight == mTotal && mMapEntries.size() == static_cast<std::size_t>(mTotal);
    if (!sized) {
      throw scfa::SerializationError("State check did not pass: an influence map has the cells its size says");
    }
#if SCFA_ARCH_64BIT
    mBlipIndexValid = false;  // sim_ThreatBlipIndex: rebuilt from the loaded trees
    mCellThreatsZero.clear(); // sim_ThreatZeroCells: the loaded rows are unknown
#endif
  }

  void CInfluenceMap::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef& /*ownerRef*/
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    scfa::RRef armyRef{};
    armyRef.mObj = mArmy;
    armyRef.mType = mArmy ? scfa::CachedLookup<moho::CArmyImpl>(gCArmyImplType) : nullptr;
    scfa::WriteRawPointer(archive, armyRef, scfa::TrackedPointerState::Unowned, owner);

    archive->WriteInt(mTotal);
    archive->WriteInt(mWidth);
    archive->WriteInt(mHeight);
    archive->WriteInt(mGridSize);
    archive->Write(scfa::CachedLookup<fa::map<std::uint32_t, std::int32_t>>(gBlipCellMapType), &mBlipCells, owner);
    archive->Write(scfa::CachedLookup<fa::vector<moho::InfluenceGrid>>(gInfluenceGridVectorType), &mMapEntries, owner);
  }
} // namespace moho

namespace moho
{
  struct CInfluenceMapSerializer : scfa::SerSaveLoadHelper<CInfluenceMap>
  {};
} // namespace moho

namespace
{
  moho::CInfluenceMapSerializer gCInfluenceMapSerializer;
} // namespace
