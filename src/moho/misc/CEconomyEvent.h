// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"
#include "scfa/core/containers/DList.h"
#include "moho/containers/TDatList.h"
#include "moho/lua/CScrLuaBinderFwd.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/script/CScriptEvent.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Unit;
  class CEconomy;

  /**
   * Runtime economy pair used by CEconomyEvent serializers and transfer logic.
   */
  struct SEconValue
  {
    /**
     * Saves this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SEconValue>::Serialize`.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Loads this object's members. Inlined into
     * `scfa::SerSaveLoadHelper<SEconValue>::Deserialize`.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    float energy;
    float mass;

    static scfa::RType* sType;
  };

  /**
   * Army economy queue node consumed by CEconomyEvent tick path.
   */
  struct CEconRequest
  {
    SCFA_TYPE_POOLED(
      CEconRequest
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    CEconRequest() = default;

    /**
     * Initializes one economy-request node from requested-per-second values
     * and links it into `economy->mConsumptionData`.
     */
    CEconRequest(const SEconValue& perSecond, CEconomy* economy);

    /**
     * Allocates one `CEconRequest`, resets intrusive links/economy values, and
     * publishes the object as an unowned construct result.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Deserializes requested and granted economy-value lanes.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes requested and granted economy-value lanes.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Computes limiting economy fulfillment ratio as min(granted/requested)
     * across energy and mass lanes when requested values are positive.
     */
    [[nodiscard]] float LimitingRate() const;

    TDatListItem<void, void> mNode;
    SEconValue mRequested;
    SEconValue mGranted;

    static scfa::RType* sType;
  };

  /**
   * the owning unit's `mEconomyEventListHead`. It sits four bytes past
   * `CScriptEvent`'s 0x44 because its `noncopyable` base may not share an
   * address with the one inside `CScriptObject`.
   */
  class CEconomyEvent : public CScriptEvent, public scfa::DListItem<CEconomyEvent>
  {
  public:
    SCFA_TYPE_POOLED(
      CEconomyEvent
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Creates one timed economy request event for a unit, wires Lua object
     * state, and links request data into army economy processing lists.
     */
    CEconomyEvent(
      Unit* unit,
      float requestedEnergy,
      float requestedMass,
      float durationSeconds,
      const LuaPlus::LuaObject& progressCallback
    );

    /**
     * Default constructor used by serializer construct helper paths.
     */
    CEconomyEvent();

    ~CEconomyEvent() override;

    [[nodiscard]]
    scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Processes one economy-event tick: mirrors request rates to owning unit, consumes granted resources, invokes
     * progress callback, and signals the task event when complete.
     */
    void ProcessTick();

    [[nodiscard]]
    bool IsDone() const noexcept;

    /**
     * Builds a default economy event for an archive load and hands it back
     * unowned; its members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads the `CScriptEvent` base, the unit, the per-tick request, the owned `CEconRequest` (deleting the one it
     * replaces), the progress callback and the tick counters.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves what `MemberDeserialize` loads; the request is written owned.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    static scfa::RType* sType;
    static scfa::RType* sPointerType;

    /**
     * Lazily resolves and caches the reflection descriptor for `CEconomyEvent*`.
     */
    [[nodiscard]] static scfa::RType* GetPointerType();

    Unit* mUnit;
    SEconValue mRequestedPerTick;
    CEconRequest* mRequest;
    LuaPlus::LuaObject mProgressCallback;
    std::int32_t mRemainingTicks;
    std::int32_t mTotalTicks;
  };

  template <>
  class CScrLuaMetatableFactory<CEconomyEvent> final : public CScrLuaObjectFactory
  {
  public:
    CScrLuaMetatableFactory();

    [[nodiscard]]
    static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    static CScrLuaMetatableFactory sInstance;
  };

  class CEconomyEventTypeInfo : public scfa::RType
  {
  public:
    ~CEconomyEventTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  using CreateEconomyEvent_LuaFuncDef = ::moho::CScrLuaBinder;

  using RemoveEconomyEvent_LuaFuncDef = ::moho::CScrLuaBinder;

  using EconomyEventIsDone_LuaFuncDef = ::moho::CScrLuaBinder;

  int cfunc_CreateEconomyEvent(lua_State* luaContext);

  int cfunc_CreateEconomyEventL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `CreateEconomyEvent`.
   */
  CScrLuaInitForm* func_CreateEconomyEvent_LuaFuncDef();

  int cfunc_RemoveEconomyEvent(lua_State* luaContext);

  int cfunc_RemoveEconomyEventL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `RemoveEconomyEvent`.
   */
  CScrLuaInitForm* func_RemoveEconomyEvent_LuaFuncDef();

  int cfunc_EconomyEventIsDone(lua_State* luaContext);

  int cfunc_EconomyEventIsDoneL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `EconomyEventIsDone`.
   */
  CScrLuaInitForm* func_EconomyEventIsDone_LuaFuncDef();

  [[nodiscard]]
  CEconomyEvent* func_GetCEconomyEvent(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

} // namespace moho

namespace scfa
{
} // namespace scfa
