// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "moho/entity/Motor.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/script/CScriptObject.h"

namespace scfa
{
  struct SerHelperBase;
} // namespace scfa

namespace LuaPlus
{
  class LuaState;
} // namespace LuaPlus

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  /**
   * Concrete entity motor that keeps one sink-speed lane and exposes script-object behavior.
   */
  class MotorSinkAway final : public Motor, public CScriptObject, public InstanceCounter<MotorSinkAway>
  {
  public:
    static scfa::RType* sType;

    MotorSinkAway();

    MotorSinkAway(LuaPlus::LuaState* state, float sinkDeltaY);

    ~MotorSinkAway() override;

    [[nodiscard]] scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    void Update(Entity* entity) override;

    /**
     * Builds a new `MotorSinkAway` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads `Motor` and `CScriptObject` base state, then the sink-speed
     * scalar.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves `Motor` and `CScriptObject` base state, then the sink-speed
     * scalar.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    float mSinkDeltaY;
  };

  template <>
  class CScrLuaMetatableFactory<MotorSinkAway> final : public CScrLuaObjectFactory
  {
  public:
    [[nodiscard]]
    static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CScrLuaMetatableFactory sInstance;
  };

  class MotorSinkAwayTypeInfo final : public scfa::RType
  {
  public:
    MotorSinkAwayTypeInfo();

    ~MotorSinkAwayTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    static void AddBase_CScriptObject(scfa::RType* typeInfo);

    static void AddBase_Motor(scfa::RType* typeInfo);
  };

  struct MotorSinkAwaySerializer : scfa::SerSaveLoadHelper<MotorSinkAway>
  {};

  void register_MotorSinkAwayTypeInfo();

  /**
   * Forces this translation unit's global `MotorSinkAwaySerializer` instance to
   * link into the reflection bootstrap sequence.
   */
  int register_MotorSinkAwaySerializer();

  int register_CScrLuaMetatableFactory_MotorSinkAway_Index();
} // namespace moho
