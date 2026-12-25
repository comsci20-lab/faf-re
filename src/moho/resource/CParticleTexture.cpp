// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CParticleTexture.h"

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  scfa::RType* CParticleTexture::sType = nullptr;

  CParticleTexture::CParticleTexture(
    const char* const texturePath
  )
    : CountedObject()
    , mTexturePath()
    , mTextureResource()
  {
    mTexturePath.assign_owned(texturePath != nullptr ? texturePath : "");
  }

  CParticleTexture::~CParticleTexture()
  {
    mTextureResource.reset();
    mTexturePath.tidy(true, 0u);
  }

} // namespace moho

namespace moho
{
  void CParticleTexture::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    fa::string path;
    archive.ReadString(&path);
    result.SetUnowned(scfa::MakeRRef(new CParticleTexture(path.c_str())), 1u);
  }

  void CParticleTexture::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WriteString(&mTexturePath);
    result.SetUnowned(1u);
  }

  struct CParticleTextureSaveConstruct : scfa::SerSaveConstructHelper<CParticleTexture>
  {};

  struct CParticleTextureConstruct : scfa::SerConstructHelper<CParticleTexture>
  {};
} // namespace moho

namespace
{
  moho::CParticleTextureSaveConstruct gCParticleTextureSaveConstruct;

  moho::CParticleTextureConstruct gCParticleTextureConstruct;
} // namespace
