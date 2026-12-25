// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/HSound.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"
#include "moho/audio/CSndParams.h"

namespace moho
{
  scfa::RType* HSound::sType = nullptr;

  CScrLuaMetatableFactory<HSound> CScrLuaMetatableFactory<HSound>::sInstance{};
} // namespace moho

/**
 * Stores one metatable-factory index used by `CScrLuaObjectFactory::Get`.
 */
moho::CScrLuaMetatableFactory<moho::HSound>::CScrLuaMetatableFactory()
  : CScrLuaObjectFactory(CScrLuaObjectFactory::AllocateFactoryObjectIndex())
{}

moho::CScrLuaMetatableFactory<moho::HSound>& moho::CScrLuaMetatableFactory<moho::HSound>::Instance()
{
  return sInstance;
}

/**
 * Builds one simple metatable table for `HSound` userdata lanes.
 */
LuaPlus::LuaObject moho::CScrLuaMetatableFactory<moho::HSound>::Create(
  LuaPlus::LuaState* const state
)
{
  return SCR_CreateSimpleMetatable(state);
}

namespace moho
{
  /**
   * Initializes one script-visible sound-handle object and binds the
   * owner `CSndParams` context used for loop-state checks.
   */
  HSound::HSound(
    CSndParams* const ownerParams
  )
    : CScriptEvent()
    , mSimLoopLink()
    , mLoopCue(nullptr)
    , mLoopOwnerContext(ownerParams)
    , mAffectsDucking(0u)
    , mOpaque55{}
  {}

  /**
   * Unlinks the handle from active loop-lists, tears down base script/event
   * state, and optionally releases object storage.
   */
  HSound* HSound::Destroy(
    const std::uint8_t flags
  )
  {
    mSimLoopLink.ListUnlink();

    this->CScriptEvent::~CScriptEvent();
    if ((flags & 0x1u) != 0u) {
      ::operator delete(this);
    }

    return this;
  }

  /**
   * Obtains cached `HSound` metatable object from Lua object-factory storage.
   */
  LuaPlus::LuaObject* func_CreateLuaHSound(
    LuaPlus::LuaObject* const object,
    LuaPlus::LuaState* const state
  )
  {
    *object = CScrLuaMetatableFactory<HSound>::Instance().Get(state);
    return object;
  }

  /**
   * Constructs Lua object lanes and binds this `HSound` instance into script
   * userdata/object state.
   */
  void func_CreateLuaHSoundObject(
    LuaPlus::LuaState* const state,
    HSound* const sound
  )
  {
    if (state == nullptr || sound == nullptr) {
      return;
    }

    LuaPlus::LuaObject arg3{};
    LuaPlus::LuaObject arg2{};
    LuaPlus::LuaObject arg1{};
    LuaPlus::LuaObject klass{};
    (void)func_CreateLuaHSound(&klass, state);
    sound->CreateLuaObject(klass, arg1, arg2, arg3);
  }

} // namespace moho
