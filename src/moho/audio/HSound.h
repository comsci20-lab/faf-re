// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/containers/TDatList.h"
#include "moho/script/CScriptEvent.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class AudioEngine;
  class CSndParams;
  class IXACTCue;

  /**
   * Sound handle object shared by sim/user audio paths.
   *
   * It is also an intrusive loop-list node (used by CSimSoundManager).
   *
   * Only fields consumed by sim audio code are semantically named.
   */
  class HSound : public CScriptEvent
  {
  public:
    static scfa::RType* sType;

    /**
     * Builds one script-backed loop-handle object and binds its owner
     * `CSndParams` context pointer for follow-up loop-state checks.
     */
    explicit HSound(CSndParams* ownerParams);

    /**
     * Unlinks this handle from the intrusive loop list, runs base
     * `CScriptEvent` teardown, and optionally frees object storage.
     */
    virtual HSound* Destroy(std::uint8_t flags);

  public:
    TDatListItem<HSound, void> mSimLoopLink;
    IXACTCue* mLoopCue;
    CSndParams* mLoopOwnerContext;
    std::uint8_t mAffectsDucking;
    std::uint8_t mOpaque55[0x03];

    /**
     * Checks whether the active loop cue has stopped (or lost engine context) and signals this task-event when the
     * handle is complete.
     */
    [[nodiscard]] bool UpdateLoopCompletionState(const std::shared_ptr<AudioEngine>& engine);
  };

  template <>
  class CScrLuaMetatableFactory<HSound> final : public CScrLuaObjectFactory
  {
  public:
    static CScrLuaMetatableFactory& Instance();

  protected:
    /**
     * Builds the default metatable for `HSound` Lua userdata.
     */
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    CScrLuaMetatableFactory();
    static CScrLuaMetatableFactory sInstance;
  };

  /**
   * Returns cached `HSound` metatable object from Lua object-factory storage.
   */
  LuaPlus::LuaObject* func_CreateLuaHSound(LuaPlus::LuaObject* object, LuaPlus::LuaState* state);

  /**
   * Creates and binds Lua userdata/object state for one script-visible
   * `HSound` instance.
   */
  void func_CreateLuaHSoundObject(LuaPlus::LuaState* state, HSound* sound);
} // namespace moho
