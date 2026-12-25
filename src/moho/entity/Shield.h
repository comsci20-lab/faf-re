// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Entity.h"
#include "moho/lua/CScrLuaBinderFwd.h"

struct lua_State;

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Shield : public Entity, public InstanceCounter<Shield>
  {
  public:
    static scfa::RType* sPointerType;

    /**
     * Serializer construction lane: initializes Shield with default collision
     * bucket flags under one simulation owner.
     */
    explicit Shield(Sim* sim);

    /**
     * Lua construction lane: reserves one Shield-family entity id using the provided source index, binds Lua object
     * state, and links into `Sim::mShields`.
     */
    Shield(Sim* sim, const LuaPlus::LuaObject& luaObject, std::uint32_t armySourceIndex);

    /**
     * Returns cached reflection descriptor for Shield.
     */
    [[nodiscard]]
    scfa::RType* GetClass() const override;

    /**
     * Lazily resolves and caches reflected RTTI for `Shield*`.
     */
    [[nodiscard]] static scfa::RType* GetPointerType();

    /**
     * Packs {this, GetClass()} as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Unlinks this shield from Sim shield-list and decrements the shield
     * instance-stat lane before base entity teardown.
     */
    ~Shield() override;

    /**
     * Runtime type probe override for shield entities.
     */
    Shield* IsShield() override;

    /**
     * Reads the owning `Sim*` and builds a new shield on it for an archive
     * load; its members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * A shield saves nothing of its own: it loads its `Entity` base.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves its `Entity` base.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;
  };

  /**
   * Unwraps raw Lua callback context and forwards to `cfunc__c_CreateShieldL`.
   */
  int cfunc__c_CreateShield(lua_State* luaContext);

  /**
   * Publishes global Lua binder metadata for `_c_CreateShield`.
   */
  CScrLuaInitForm* func__c_CreateShield_LuaFuncDef();

  /**
   * Validates `(luaobj, spec)`, derives shield source index from optional
   * `spec.Owner`, creates one `Shield`, and pushes its Lua object.
   */
  int cfunc__c_CreateShieldL(LuaPlus::LuaState* state);

  class ShieldTypeInfo : public scfa::RType
  {
  public:
    /**
     * Scalar deleting destructor thunk for ShieldTypeInfo.
     */
    ~ShieldTypeInfo() override;

    /**
     * Returns the reflection type name literal for Shield.
     */
    [[nodiscard]]
    const char* GetName() const override;

    /**
     * Sets Shield size and registers Entity base-field metadata.
     */
    void Init() override;
  };
} // namespace moho
