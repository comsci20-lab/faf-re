// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/effects/rendering/IEffect.h"
#include "moho/effects/rendering/IEffectManager.h"
#include "moho/script/CScriptObject.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  /**
   * Emits one unowned tracked pointer lane for `IEffectManager*`.
   */
  scfa::WriteArchive* SerializeIEffectManagerPointer(
    moho::IEffectManager** const managerField,
    scfa::WriteArchive* const archive
  )
  {
    archive->WritePointer<moho::IEffectManager>(
      managerField ? *managerField : nullptr, scfa::TrackedPointerState::Unowned, scfa::RRef{}
    );
    return archive;
  }

} // namespace

namespace moho
{
  /**
   * Loads `CScriptObject` base payload, then reads one unowned
   * `IEffectManager*` pointer lane and one trailing integer lane.
   */
  void IEffect::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    const scfa::RRef nullOwner{};
    archive->Read(scfa::RTypeOf<moho::CScriptObject>(), static_cast<moho::CScriptObject*>(this), nullOwner);

    moho::IEffectManager* manager = nullptr;
    archive->ReadPointer(&manager, &nullOwner);
    mManager = manager;

    archive->ReadInt(&mScriptObjectToken);
  }

  /**
   * Saves `CScriptObject` base payload, then writes one unowned
   * `IEffectManager*` pointer lane and one trailing integer lane.
   */
  void IEffect::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    const scfa::RRef nullOwner{};
    archive->Write(scfa::RTypeOf<moho::CScriptObject>(), static_cast<const moho::CScriptObject*>(this), nullOwner);

    moho::IEffectManager* manager = GetManager();
    (void)SerializeIEffectManagerPointer(&manager, archive);

    archive->WriteInt(mScriptObjectToken);
  }
} // namespace moho

namespace moho
{
  struct IEffectSerializer : scfa::SerSaveLoadHelper<IEffect>
  {};
} // namespace moho

namespace
{
  moho::IEffectSerializer gIEffectSerializer;
} // namespace
