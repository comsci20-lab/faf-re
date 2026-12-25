// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/command/SSTITarget.h"
#include "moho/sim/SOCellPos.h"

namespace moho
{
  enum class EUnitCommandType : std::int32_t;
  struct SSTICommandIssueData;
  using EntId = std::int32_t;

  /**
   * Both element lists are `scfa::fastvector_n`, not `fa::vector`: the
   * constructor binds each list's four pointer lanes to an inline window of two
   * elements that sits inside the payload. `MemberDeserialize` confirms the
   * element types from the other side: it looks up
   * `scfa::fastvector<moho::EntId>` and `scfa::fastvector<moho::SOCellPos>`.
   *
   * Modelling these as `fa::vector` shifted every lane one word, so `func_GetEntitiesUnderCursor` read a null begin
   * against a live end and walked from address zero.
   */
  struct SSTICommandVariableData
  {
    static scfa::RType* sType;

    EUnitCommandType mCmdType;
    SSTITarget mTarget1;
    scfa::fastvector_n<EntId, 2> mEntIds;
    SSTITarget mTarget2;
    std::int32_t v14; // ctor leaves this lane unwritten
    scfa::fastvector_n<SOCellPos, 2> mCells;
    std::int32_t mMaxCount;
    std::int32_t mCount;
    std::uint32_t v23;

    /**
     * Initializes command-variable payload lanes to default/empty command state
     * (`None` targets, empty vectors, and unset count limits).
     */
    SSTICommandVariableData();

    /**
     * Copy-constructs the full command-variable payload including target lanes
     * and variable cell vector storage.
     */
    SSTICommandVariableData(const SSTICommandVariableData& other);

    /**
     * Initializes variable-payload lanes from one command-issue payload
     * (`mCmdType`, both targets, cell list, and count limits).
     */
    explicit SSTICommandVariableData(const SSTICommandIssueData& issueData);

    /**
     * Releases command payload vectors (`mCells`, `mEntIds`) and restores their
     * inline-storage lanes.
     */
    ~SSTICommandVariableData();

    /**
     * Loads one command-variable payload lane from archive storage.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Stores one command-variable payload lane to archive storage.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  /**
   * True for the movement/engagement command families -- `Move`, `Attack`, `Patrol`, their `Form*` variants and `Guard`
   * -- the commands that keep a unit's navigation busy.
   */
  [[nodiscard]] bool IsSpeedThroughBusyCommandType(EUnitCommandType commandType) noexcept;

  // 8-aligned through its two `fastvector_n`s.

  /**
   * Constructs/preregisters RTTI metadata for `SSTICommandVariableData`.
   */
  [[nodiscard]] scfa::RType* preregister_SSTICommandVariableDataTypeInfo();
} // namespace moho
