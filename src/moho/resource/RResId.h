// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/String.h"

namespace moho
{
  /**
   * Reflection type init sets `sizeof(RResId) = 0x1C`.
   */
  struct RResId
  {
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<RResId>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive);

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<RResId>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    static scfa::RType* sType;

    [[nodiscard]] static scfa::RType* StaticGetClass();

    fa::string name;
  };

  /**
   * Completes a resource path using the source-file directory and collapses
   * separator / `.` / `..` path segments into canonical form.
   */
  [[nodiscard]] fa::string RES_CompletePath(scfa::StrArg resourceName, scfa::StrArg sourceName);

  /**
   * Reflection descriptor for `RResId` with filename lexical semantics.
   */
  class RResIdType final : public scfa::RType
  {
  public:
    RResIdType();

    ~RResIdType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    bool SetLexical(const scfa::RRef& ref, const char* lexical) const override;

    void Init() override;
  };
} // namespace moho
