// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/animation/CAniPose.h"

namespace moho
{
  class CAniPoseBoneTypeInfo final : public scfa::RType
  {
  public:
    ~CAniPoseBoneTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Initializes reflection metadata for `CAniPoseBone` (`sizeof = 0x4C`).
     */
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI metadata for `CAniPoseBone`.
   */
  [[nodiscard]] scfa::RType* preregister_CAniPoseBoneTypeInfo();

  /**
   * Preregisters `CAniPoseBone` RTTI.
   */
  void register_CAniPoseBoneTypeInfo();

  /**
   * Constructs/preregisters startup RTTI metadata for
   * `scfa::fastvector<CAniPoseBone>`.
   */
  [[nodiscard]] scfa::RType* preregister_FastVectorCAniPoseBoneType();

  /**
   * Preregisters `fastvector<CAniPoseBone>` RTTI.
   */
  void register_FastVectorCAniPoseBoneType();
} // namespace moho

namespace scfa
{
  template <class T>
  class RFastVectorType;

  template <>
  class RFastVectorType<moho::CAniPoseBone> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    /**
     * Initializes reflected fast-vector size/version and serializer callbacks.
     */
    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa
