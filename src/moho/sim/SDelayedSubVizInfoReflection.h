// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/sim/CIntelGrid.h"

namespace scfa
{
  template <class T>
  class RVectorType;

  /**
   * Reflection/indexing adapter for `fa::vector<moho::SDelayedSubVizInfo>`.
   */
  template <>
  class RVectorType<moho::SDelayedSubVizInfo> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Creates a typed `RRef` lane for one `SDelayedSubVizInfo` object pointer.
   */
  scfa::RRef* RRef_SDelayedSubVizInfo(scfa::RRef* outRef, moho::SDelayedSubVizInfo* value);
} // namespace scfa

namespace moho
{
  struct SDelayedSubVizInfoSerializer : scfa::SerSaveLoadHelper<SDelayedSubVizInfo>
  {};

  /**
   * Forces this translation unit's global `SDelayedSubVizInfoSerializer`
   * instance to link into the reflection bootstrap sequence.
   */
  void register_SDelayedSubVizInfoSerializer();

  /**
   * Constructs/preregisters reflection metadata for `SDelayedSubVizInfo`.
   */
  [[nodiscard]] scfa::RType* preregister_SDelayedSubVizInfoTypeInfo();

  [[nodiscard]] scfa::RType* register_SDelayedSubVizInfoVectorType();

  /**
   * Registers the delayed-sub-viz vector RTTI lane.
   */
  void register_SDelayedSubVizInfoVectorTypeStartup();
} // namespace moho
