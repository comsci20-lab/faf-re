// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include "moho/effects/rendering/EffectSteps.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "moho/effects/rendering/CEffectManagerImpl.h"
#include "moho/effects/rendering/IEffect.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] moho::IEffect* DecodeTrackedIEffect(
    const scfa::TrackedPointerInfo& tracked
  )
  {
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, moho::IEffect::StaticGetClass());
    return static_cast<moho::IEffect*>(upcast.mObj);
  }

  [[nodiscard]] moho::IEffect* ReadOwnedIEffectPointer(
    scfa::ReadArchive* const archive,
    const scfa::RRef& ownerRef
  )
  {
    scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    if (tracked.state == scfa::TrackedPointerState::Unowned) {
      tracked.state = scfa::TrackedPointerState::Owned;
    } else {
      SCFA_ASSERT(tracked.state == scfa::TrackedPointerState::Owned);
    }

    return DecodeTrackedIEffect(tracked);
  }

  void WriteOwnedIEffectPointer(
    scfa::WriteArchive* const archive,
    moho::IEffect* const effect,
    const scfa::RRef& ownerRef
  )
  {
    scfa::WriteRawPointer(archive, scfa::MakeRRef(effect), scfa::TrackedPointerState::Owned, ownerRef);
  }

} // namespace

namespace moho
{
  /**
   * Reads owned `IEffect` pointers from archive until null terminator and
   * relinks each effect into `CEffectManagerImpl::mActiveEffects`.
   */
  void CEffectManagerImpl::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    for (;;) {
      moho::IEffect* const effect = ReadOwnedIEffectPointer(archive, scfa::RRef{});
      if (effect == nullptr) {
        break;
      }
      effect->ListLinkBefore(&mActiveEffects);
    }
    // sim_EffectSteps: the records are made again from the loaded list on the next tick.
    CEffectSteps::Drop(this);
  }

  /**
   * Writes `mActiveEffects` entries as owned tracked pointers, followed by a
   * null-pointer terminator.
   */
  void CEffectManagerImpl::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    if (CEffectSteps* const steps = CEffectSteps::Of(this); steps != nullptr) {
      steps->TouchAll(); // sim_EffectSteps: the effects hold their newest values before they are written
    }
    for (moho::IEffect* const effect : mActiveEffects.owners()) {
      WriteOwnedIEffectPointer(archive, effect, scfa::RRef{});
    }

    WriteOwnedIEffectPointer(archive, nullptr, scfa::RRef{});
  }
} // namespace moho

namespace moho
{
  struct CEffectManagerImplSerializer : scfa::SerSaveLoadHelper<CEffectManagerImpl>
  {};
} // namespace moho

namespace
{
  moho::CEffectManagerImplSerializer gCEffectManagerImplSerializer;
} // namespace
