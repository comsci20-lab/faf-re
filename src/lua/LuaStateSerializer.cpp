// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "lua/LuaObject.h"
#include "scfa/core/reflection/Reflection.h"

using namespace LuaPlus;

namespace LuaPlus
{
  void LuaState::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  )
  {
    LuaState* rootState = nullptr;
    archive->ReadPointer(&rootState, &ownerRef);

    const scfa::RRef rootThreadRef = scfa::MakeRRef(rootState->m_state);
    lua_State* thread = nullptr;
    archive->ReadPointer(&thread, &rootThreadRef);
    SetState(thread);
  }

  void LuaState::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  )
  {
    archive->WritePointer(m_rootState, scfa::TrackedPointerState::Unowned, ownerRef);
    archive->WritePointer(m_state, scfa::TrackedPointerState::Unowned, scfa::MakeRRef(m_rootState->m_state));
  }

  void LuaState::MemberConstruct(
    scfa::ReadArchive&,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    result.SetUnowned(scfa::MakeRRef(new LuaState(UNBOUND)), 0u);
  }

  void LuaState::MemberSaveConstructArgs(
    scfa::WriteArchive&,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    if (m_rootState == this) {
      throw scfa::SerializationError("State check did not pass: !isMainThread");
    }
    result.SetUnowned(0u);
  }

  struct LuaStateSaveConstruct : scfa::SerSaveConstructHelper<LuaState>
  {};

  struct LuaStateConstruct : scfa::SerConstructHelper<LuaState>
  {};
} // namespace LuaPlus

namespace
{
  LuaStateSaveConstruct gLuaStateSaveConstruct;

  LuaStateConstruct gLuaStateConstruct;

} // namespace

namespace LuaPlus
{
  struct LuaStateSerializer : scfa::SerSaveLoadHelper<LuaState>
  {};
} // namespace LuaPlus

namespace
{
  LuaPlus::LuaStateSerializer gLuaStateSerializer;
} // namespace
