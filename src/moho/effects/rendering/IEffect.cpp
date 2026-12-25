// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/effects/rendering/IEffect.h"

#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "moho/effects/rendering/CEffectManagerImpl.h"
#include "moho/sim/Sim.h"

namespace moho
{
  scfa::RType* IEffect::sType = nullptr;
  scfa::RType* IEffect::sPointerType = nullptr;

  /**
   * Constructs `sDescriptor` on the first call, `atexit` -- and resolves `typeid(IEffect*)` into `sPointerType`. The
   * descriptor is never read by name: its constructor pre-registers it, and that is what the lookup finds.
   */
  scfa::RType* IEffect::GetPointerType()
  {
    static scfa::RPointerType<IEffect> sDescriptor;

    if (!sPointerType) {
      sPointerType = scfa::LookupRType(typeid(IEffect*));
    }
    return sPointerType;
  }

  IEffect::IEffect()
    : CScriptObject()
    , mManager(nullptr)
    , mScriptObjectToken(-1)
  {}

  namespace
  {
    /**
     * The `IEffect` metatable object for `state`, as the first argument of `CScriptObject`'s binding constructor.
     * `func_CreateLuaIEffect` fills a caller-provided slot.
     */
    [[nodiscard]] LuaPlus::LuaObject IEffectMetatable(
      LuaPlus::LuaState* const state
    )
    {
      LuaPlus::LuaObject metatable;
      if (state == nullptr) {
        return metatable; // a hosted effect (no sim): no script object (CScriptObject::CreateLuaObject makes none)
      }
      (void)func_CreateLuaIEffect(&metatable, state);
      return metatable;
    }

    /**
     * The sim's Lua state. Added in our engine implementation (server mode, plan WP9.3): a manager hosted outside a sim
     * (CHostedEffectManager.h) has none.
     */
    [[nodiscard]] LuaPlus::LuaState* EffectLuaState(
      const CEffectManagerImpl* const manager
    )
    {
      Sim* const sim = manager->GetSim();
      return sim != nullptr ? sim->mLuaState : nullptr;
    }
  } // namespace

  /**
   * Evaluates the three empty `LuaObject` arguments first (right to left), then `manager->GetSim()` through the
   * manager's vtable and the metatable for that sim's Lua state, and chains into `CScriptObject`.
   */
  IEffect::IEffect(
    CEffectManagerImpl* const manager,
    const int scriptObjectToken
  )
    : CScriptObject(
        IEffectMetatable(EffectLuaState(manager)),
        LuaPlus::LuaObject{},
        LuaPlus::LuaObject{},
        LuaPlus::LuaObject{}
      )
    , mManager(manager)
    , mScriptObjectToken(scriptObjectToken)
  {}

  /**
   * Returns the reflection descriptor for `IEffect`, resolving it into
   * `sType` on first use.
   */
  scfa::RType* IEffect::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(IEffect));
    }
    return sType;
  }

  scfa::RType* IEffect::GetClass() const
  {
    return StaticGetClass();
  }

  scfa::RRef IEffect::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  IEffectManager* IEffect::GetManager() const noexcept
  {
    return mManager;
  }

  IEffect::~IEffect() = default;

  void IEffect::OnInit(
    const std::int32_t,
    const char*
  )
  {}

  fa::string* IEffect::GetStringParam(
    const std::int32_t
  )
  {
    return nullptr;
  }

  CParticleTexture** IEffect::GetTextureParam(
    CParticleTexture** const outTexture,
    const std::int32_t
  )
  {
    *outTexture = nullptr;
    return outTexture;
  }

  float IEffect::GetFloatParam(
    const std::int32_t
  )
  {
    return 0.0f;
  }

  moho::math::Vector3f* IEffect::GetVectorParam(
    moho::math::Vector3f* const outValue,
    const std::int32_t
  )
  {
    *outValue = moho::math::Vector3f::Zero();
    return outValue;
  }

  Vector4f* IEffect::GetQuatParam(
    Vector4f* const outValue,
    const std::int32_t
  )
  {
    outValue->x = 0.0f;
    outValue->y = 0.0f;
    outValue->z = 0.0f;
    outValue->w = 0.0f;
    return outValue;
  }

  SEfxCurve* IEffect::GetCurveParam(
    const std::int32_t
  )
  {
    return nullptr;
  }

  void IEffect::SetVectorParam(
    const std::int32_t,
    const moho::math::Vector3f*
  )
  {}

  void IEffect::SetFloatParam(
    const std::int32_t,
    const float
  )
  {}

  void IEffect::SetNParam(
    const std::int32_t,
    const float*,
    const std::int32_t
  )
  {}

  void IEffect::SetCurveParam(
    const std::int32_t,
    const SEfxCurve*
  )
  {}

  void IEffect::SetEntity(
    Entity*
  )
  {}

  void IEffect::SetBone(
    Entity*,
    const std::int32_t
  )
  {}

  /**
   * Nothing.
   */
  void IEffect::OnTick() {}
} // namespace moho
