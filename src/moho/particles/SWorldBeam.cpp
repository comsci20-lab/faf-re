// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/particles/SWorldBeam.h"

#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  [[nodiscard]] scfa::RType* ResolveSWorldBeamBlendModeType()
  {
    return scfa::CachedLookup<moho::SWorldBeam::BlendMode>(moho::SWorldBeam::sBlendModeType);
  }

  void InitializeIdentityBeamTransform(
    moho::VTransform& transform
  ) noexcept
  {
    transform.orient_.w = 1.0f;
    transform.orient_.x = 0.0f;
    transform.orient_.y = 0.0f;
    transform.orient_.z = 0.0f;
    transform.pos_.x = 0.0f;
    transform.pos_.y = 0.0f;
    transform.pos_.z = 0.0f;
  }
} // namespace

namespace moho
{
  SWorldBeam::SWorldBeam()
  {
    InitializeIdentityBeamTransform(mCurStart);
    InitializeIdentityBeamTransform(mLastStart);
    InitializeIdentityBeamTransform(mCurEnd);
    InitializeIdentityBeamTransform(mLastEnd);

    mTexture1 = CountedPtr_CParticleTexture{};
    mTexture2 = CountedPtr_CParticleTexture{};
  }

  void SWorldBeam::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Read(scfa::RTypeOf<moho::VTransform>(), &mCurStart, nullOwner);
    archive->Read(scfa::RTypeOf<moho::VTransform>(), &mLastStart, nullOwner);
    archive->ReadBool(&mFromStart);
    archive->Read(scfa::RTypeOf<moho::VTransform>(), &mCurEnd, nullOwner);
    archive->Read(scfa::RTypeOf<moho::VTransform>(), &mLastEnd, nullOwner);
    archive->ReadFloat(&mLastInterpolation);
    archive->Read(scfa::RTypeOf<moho::math::Vector3<float>>(), &mStart, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Vector3<float>>(), &mEnd, nullOwner);
    archive->ReadFloat(&mWidth);
    archive->Read(scfa::RTypeOf<moho::Vector4f>(), &mStartColor, nullOwner);
    archive->Read(scfa::RTypeOf<moho::Vector4f>(), &mEndColor, nullOwner);
    archive->Read(scfa::RTypeOf<moho::CountedPtr_CParticleTexture>(), &mTexture1, nullOwner);
    archive->Read(scfa::RTypeOf<moho::CountedPtr_CParticleTexture>(), &mTexture2, nullOwner);
    archive->ReadFloat(&mUShift);
    archive->ReadFloat(&mVShift);
    archive->Read(ResolveSWorldBeamBlendModeType(), &mBlendMode, nullOwner);
  }

  void SWorldBeam::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Write(scfa::RTypeOf<moho::VTransform>(), &mCurStart, nullOwner);
    archive->Write(scfa::RTypeOf<moho::VTransform>(), &mLastStart, nullOwner);
    archive->WriteBool(mFromStart);
    archive->Write(scfa::RTypeOf<moho::VTransform>(), &mCurEnd, nullOwner);
    archive->Write(scfa::RTypeOf<moho::VTransform>(), &mLastEnd, nullOwner);
    archive->WriteFloat(mLastInterpolation);
    archive->Write(scfa::RTypeOf<moho::math::Vector3<float>>(), &mStart, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Vector3<float>>(), &mEnd, nullOwner);
    archive->WriteFloat(mWidth);
    archive->Write(scfa::RTypeOf<moho::Vector4f>(), &mStartColor, nullOwner);
    archive->Write(scfa::RTypeOf<moho::Vector4f>(), &mEndColor, nullOwner);
    archive->Write(scfa::RTypeOf<moho::CountedPtr_CParticleTexture>(), &mTexture1, nullOwner);
    archive->Write(scfa::RTypeOf<moho::CountedPtr_CParticleTexture>(), &mTexture2, nullOwner);
    archive->WriteFloat(mUShift);
    archive->WriteFloat(mVShift);
    archive->Write(ResolveSWorldBeamBlendModeType(), &mBlendMode, nullOwner);
  }
} // namespace moho

namespace moho
{
  struct SWorldBeamSerializer : scfa::SerSaveLoadHelper<SWorldBeam>
  {};
} // namespace moho

namespace
{
  moho::SWorldBeamSerializer gSWorldBeamSerializer;
} // namespace
