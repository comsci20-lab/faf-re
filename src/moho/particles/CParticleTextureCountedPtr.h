// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/CountedObject.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CParticleTexture;
  template <class T>
  class RCountedPtrType;

  /**
   * Models one intrusive counted-pointer lane to `CParticleTexture` used by
   * world beam/particle payload serialization.
   */
  using CountedPtr_CParticleTexture = CountedPtr<CParticleTexture>;

  template <>
  class RCountedPtrType<moho::CParticleTexture> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    RCountedPtrType();
    ~RCountedPtrType() override;

    [[nodiscard]] const char* GetName() const override;
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    [[nodiscard]] const scfa::RIndexed* IsPointer() const override;
    void Init() override;
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    size_t GetCount(void* obj) const override;

    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  /**
   * Returns the raw particle-texture pointer lane from one counted-pointer
   * wrapper.
   */
  [[nodiscard]] CParticleTexture*
  GetCountedParticleTextureRawPointer(const CountedPtr_CParticleTexture& countedTexture) noexcept;

  /**
   * Releases one counted particle-texture pointer lane and clears it.
   */
  void ResetCountedParticleTexturePtr(CountedPtr_CParticleTexture& countedTexture) noexcept;

  /**
   * Rebinds one counted particle-texture pointer lane while preserving
   * intrusive reference-count semantics.
   */
  CountedPtr_CParticleTexture*
  AssignCountedParticleTexturePtr(CountedPtr_CParticleTexture* target, CParticleTexture* texture) noexcept;

  scfa::RType* preregister_CountedPtrCParticleTextureType();

  void register_CountedPtrCParticleTextureType();

  scfa::RType* preregister_FastVectorCountedPtrCParticleTextureType();

  void register_FastVectorCountedPtrCParticleTextureType();
} // namespace moho
