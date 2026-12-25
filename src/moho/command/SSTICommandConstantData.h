// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"
#include "moho/math/Quaternion.h"

namespace moho
{
  struct REntityBlueprint;
  struct SSTICommandIssueData;

  struct SSTICommandConstantData
  {
    static scfa::RType* sType;

    int32_t cmd;
    /**
     * Formation-script selector, `-1` when the order carries no formation.
     * `CUnitCommand::CUnitCommand` copies it in as a plain dword from the issue
     * payload, `CUnitCommand::SetFormation` resets it to `0xFFFFFFFF`. It was
     * typed `void*` here, which forced its readers to go looking for an int
     * lane in the variable-data payload instead.
     */
    int32_t mFormationScriptIndex;
    moho::math::Quaternionf origin;
    float unk1;
    REntityBlueprint* blueprint;
    fa::string unk2;

    /**
     * Loads one command-constant payload lane from archive storage.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Stores one command-constant payload lane to archive storage.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  /**
   * Constructs/preregisters RTTI metadata for `SSTICommandConstantData`.
   */
  [[nodiscard]] scfa::RType* preregister_SSTICommandConstantDataTypeInfo();

  /**
   * Initializes one published-command descriptor (`destination`) from issue-data lanes (command id, orientation/aux
   * scalars, blueprint, and Lua-object lexical payload) and returns `destination`.
   */
  SSTICommandConstantData* InitializePublishedCommandDescriptorFromIssueData(
    SSTICommandConstantData* destination,
    const SSTICommandIssueData* issueData
  );
} // namespace moho
