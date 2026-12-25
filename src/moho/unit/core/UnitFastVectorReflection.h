// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class Entity;
  class ReconBlip;
} // namespace moho

namespace scfa
{
  template <class T>
  class RFastVectorType;

  template <>
  class RFastVectorType<moho::WeakPtr<moho::Entity>> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  template <>
  class RFastVectorType<moho::ReconBlip*> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace moho
{
  /**
   * Constructs/preregisters RTTI for `fastvector<WeakPtr<Entity>>`.
   */
  [[nodiscard]] scfa::RType* register_FastVectorWeakPtrEntityType_00();

  /**
   * Registers `fastvector<WeakPtr<Entity>>` reflection.
   */
  void register_FastVectorWeakPtrEntityType();

  /**
   * Constructs/preregisters RTTI for `fastvector<ReconBlip*>`.
   */
  [[nodiscard]] scfa::RType* register_FastVectorReconBlipPtrType_00();

  /**
   * Registers `fastvector<ReconBlip*>` reflection.
   */
  void register_FastVectorReconBlipPtrType();
} // namespace moho
