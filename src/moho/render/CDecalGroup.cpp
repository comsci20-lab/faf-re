// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/CDecalGroup.h"

#include <algorithm>
#include <cstring>

#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/BinaryWriter.h"
#include "moho/render/CWldTerrainDecal.h"

namespace moho
{
  /**
   * Initializes one decal-group object with the provided group index, empty
   * display name string, and empty decal-index vector lanes.
   */
  CDecalGroup::CDecalGroup(
    const std::int32_t index
  )
    : IDecalGroup()
    , mIndex(index)
    , mName()
    , mDecals()
  {
    mName.mySize = 0u;
    mName.myRes = 15u;
    mName.bx.buf[0] = '\0';

    // fa::vector's default constructor already null-initialises all three
    // lanes.
  }

  /**
   * Releases owned decal-index storage and heap-backed name storage, then
   * resets the object into base `IDecalGroup` empty state lanes.
   */
  CDecalGroup::~CDecalGroup()
  {
    // Free the block and null all three lanes: VC8 _Tidy().
    mDecals = fa::vector<std::int32_t>{};

    if (mName.myRes >= 0x10u) {
      ::operator delete(mName.bx.ptr);
    }
    mName.mySize = 0u;
    mName.myRes = 15u;
    mName.bx.buf[0] = '\0';
  }

  /**
   * Returns the address of the stored group index lane.
   */
  std::int32_t* CDecalGroup::GetIndex()
  {
    return &mIndex;
  }

  /**
   * Returns mutable access to the group display-name string lane.
   */
  fa::string* CDecalGroup::GetName()
  {
    return &mName;
  }

  /**
   * Duplicate vtable lane for mutable group display-name string access.
   */
  fa::string* CDecalGroup::GetNameAlias()
  {
    return &mName;
  }

  /**
   * Returns mutable access to the tracked decal-index vector lane.
   */
  fa::vector<std::int32_t>* CDecalGroup::GetDecals()
  {
    return &mDecals;
  }

  /**
   * Duplicate vtable lane for mutable tracked decal-index vector access.
   */
  fa::vector<std::int32_t>* CDecalGroup::GetDecalsAlias()
  {
    return &mDecals;
  }

  /**
   * Removes one matching decal-index lane from `mDecals` and compacts the
   * trailing entries.
   */
  void CDecalGroup::RemoveFromGroup(
    const std::int32_t decalIndex
  )
  {
    auto* const found = std::find(mDecals.begin(), mDecals.end(), decalIndex);
    if (found == mDecals.end()) {
      return;
    }

    // Shift the tail down over `found` and drop mLast -- erase(pos).
    (void)mDecals.erase(found);
  }

  void CDecalGroup::WriteToStream(
    scfa::BinaryWriter& writer
  )
  {
    writer.Write(mIndex);
    writer.WriteString(mName);

    writer.Write(static_cast<std::uint32_t>(mDecals.size()));

    for (const std::int32_t decal : mDecals) {
      writer.Write(decal);
    }
  }

  /**
   * Reads `decal->mIndex`, overwrites the incoming argument slot with it, and
   * tail-jumps to slot 7. `decal` is dereferenced unconditionally.
   */
  bool CDecalGroup::Contains(
    CWldTerrainDecal* const decal
  )
  {
    return Contains(decal->mIndex);
  }

  /**
   * Walks `mDecals` from begin to end looking for `decalIndex`, then returns
   * `end != cursor` -- true when the walk broke early on a match, false when it ran to the end or the vector was empty.
   */
  bool CDecalGroup::Contains(
    const std::int32_t decalIndex
  )
  {
    return std::find(mDecals.begin(), mDecals.end(), decalIndex) != mDecals.end();
  }

  /**
   * Reads `decal->mIndex` and tail-jumps to slot 9. `decal` is dereferenced
   * unconditionally.
   */
  void CDecalGroup::Add(
    CWldTerrainDecal* const decal
  )
  {
    Add(decal->mIndex);
  }

  /**
   * Dispatches slot 7 to test membership and returns when it reports the index
   * is already tracked; otherwise appends it to `mDecals`.
   */
  void CDecalGroup::Add(
    const std::int32_t decalIndex
  )
  {
    if (!Contains(decalIndex)) {
      mDecals.push_back(decalIndex);
    }
  }

  /**
   * Reads `decal->mIndex` and tail-jumps to slot 11. `decal` is dereferenced
   * unconditionally.
   */
  void CDecalGroup::RemoveFromGroup(
    CWldTerrainDecal* const decal
  )
  {
    RemoveFromGroup(decal->mIndex);
  }

  /**
   * Inverse of `WriteToStream`: empties the decal-index lane in place, then
   * reads the group index, name, decal count.
   */
  void CDecalGroup::ReadFromStream(
    scfa::BinaryReader& reader,
    const int version
  )
  {
    (void)version;

    mDecals.clear();

    reader.Read(&mIndex, sizeof(mIndex));

    fa::string name;
    reader.ReadString(&name);
    mName = name;

    std::int32_t decalCount = 0;
    reader.Read(&decalCount, sizeof(decalCount));

    for (std::int32_t i = 0; i < decalCount; ++i) {
      std::int32_t decalIndex = 0;
      reader.Read(&decalIndex, sizeof(decalIndex));
      mDecals.push_back(decalIndex);
    }
  }
} // namespace moho
