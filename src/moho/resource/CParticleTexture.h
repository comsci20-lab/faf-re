// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include <memory>
#include "legacy/containers/String.h"
#include "moho/misc/CountedObject.h"

namespace scfa
{
  class RType;
}

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class RD3DTextureResource;

  class CParticleTexture : public CountedObject
  {
  public:
    /**
     * Reads the texture path and builds a texture on it for an archive load, handed back unowned. Inlined into
     * `SerConstructHelper<CParticleTexture>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the texture path. Inlined into
     * `SerSaveConstructHelper<CParticleTexture>::SaveConstructArgs`.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    using TextureResourceHandle = std::shared_ptr<RD3DTextureResource>;

    static scfa::RType* sType;

    explicit CParticleTexture(const char* texturePath);

    ~CParticleTexture() override;

    /**
     * boost::shared_ptr<RD3DTextureResource> & Lazily resolves one texture resource from device resources by path and
     * returns retained shared ownership.
     */
    TextureResourceHandle& GetTexture(TextureResourceHandle& outTexture);

  public:
    fa::string mTexturePath;
    TextureResourceHandle mTextureResource;
  };
} // namespace moho
