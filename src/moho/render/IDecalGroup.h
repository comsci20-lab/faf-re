// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"

namespace scfa
{
  class BinaryReader;
  class BinaryWriter;
} // namespace scfa

namespace moho
{
  class CWldTerrainDecal;

  /**
   * Base interface lane for decal grouping owners.
   *
   * The object overloads are thunks over the index overloads: each reads the
   * decal's `mIndex` out of its `CWldTerrainDecal*` argument and tail-jumps to
   * the index-taking overload. `mDecals` here is a `fa::vector<std::int32_t>`
   * of decal indices. `CDecalManager::DestroyDecal` already performs that
   * extraction by hand -- `RemoveFromGroup(decal->mIndex)` in `CWldSplat.cpp`.
   */
  class IDecalGroup
  {
  public:
    /**
     * Initializes one decal-group base object with the `IDecalGroup` vtable.
     */
    IDecalGroup();

    /// Slot 0.
    virtual ~IDecalGroup() = default;

    /// Slot 1. Address of the stored group index lane.
    [[nodiscard]] virtual std::int32_t* GetIndex() = 0;

    /// Slot 2. Duplicate lane for mutable group display-name access.
    [[nodiscard]] virtual fa::string* GetNameAlias() = 0;

    /// Slot 3. Mutable access to the group display-name string lane.
    [[nodiscard]] virtual fa::string* GetName() = 0;

    /// Slot 4. Duplicate lane for mutable tracked decal-index vector access.
    [[nodiscard]] virtual fa::vector<std::int32_t>* GetDecalsAlias() = 0;

    /// Slot 5. Mutable access to the tracked decal-index vector lane.
    [[nodiscard]] virtual fa::vector<std::int32_t>* GetDecals() = 0;

    /// Slot 6. Whether `decal`'s index is tracked by this group.
    [[nodiscard]] virtual bool Contains(CWldTerrainDecal* decal) = 0;

    /// Slot 7. Whether `decalIndex` is tracked by this group.
    [[nodiscard]] virtual bool Contains(std::int32_t decalIndex) = 0;

    /// Slot 8. Tracks `decal`'s index, if not already tracked.
    virtual void Add(CWldTerrainDecal* decal) = 0;

    /// Slot 9. Tracks `decalIndex`, if not already tracked.
    virtual void Add(std::int32_t decalIndex) = 0;

    /// Slot 10. Stops tracking `decal`'s index.
    virtual void RemoveFromGroup(CWldTerrainDecal* decal) = 0;

    /// Slot 11. Stops tracking `decalIndex`.
    virtual void RemoveFromGroup(std::int32_t decalIndex) = 0;

    /// Slot 12. Reads group index, name and tracked decal indices.
    virtual void ReadFromStream(scfa::BinaryReader& reader, int version) = 0;

    /// Slot 13. Writes group index, name and tracked decal indices.
    virtual void WriteToStream(scfa::BinaryWriter& writer) = 0;
  };
} // namespace moho
