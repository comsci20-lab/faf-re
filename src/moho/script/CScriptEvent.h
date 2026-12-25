// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"
#include "lua/LuaObject.h"
#include "moho/script/CScriptObject.h"
#include "moho/task/CTaskEvent.h"

namespace moho
{
  class CollisionBeamEntity;
  class CAimManipulator;
  class CBoneEntityManipulator;
  class CBuilderArmManipulator;
  class CAnimationManipulator;
  class CRotateManipulator;
  class CAiAttackerImpl;
  class CAiBrain;
  class CAiNavigatorImpl;
  class CAiPersonality;
  class CSlaveManipulator;
  class CThrustManipulator;
  class CPathDebugger;
  class CMatchLobby;
  class CDiscoveryService;
  class CMauiBitmap;
  class CMauiBorder;
  class CMauiControl;
  class CMauiEdit;
  class CMauiCursor;
  class CMauiFrame;
  class CMauiHistogram;
  class CMauiLuaDragger;
  class CMauiMesh;
  class CMauiMovie;
  class CPlatoon;
  class CCollisionManipulator;
  class CUnitCommand;
  class CDamage;
  class CUnitScriptTask;
  class CSlideManipulator;
  class HSound;
  class IEffect;
  class CDecalHandle;
  class IAniManipulator;
  class MotorFallDown;
  class ScriptedDecal;
  class CUIMapPreview;
  class CUIWorldMesh;
  class CUIWorldView;
  class CameraImpl;
  class CMauiItemList;
  class CMauiScrollbar;
  class CMauiText;
  class Entity;
  class UserEntity;
  class Projectile;
  class Prop;
  class ReconBlip;
  class Unit;
  class UnitWeapon;
  class UserUnit;

  class CScriptEvent : public CTaskEvent, public CScriptObject, public InstanceCounter<CScriptEvent>
  {
  public:
    /**
     * Resolves the event descriptor, including both reflected base subobjects.
     */
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Constructs task-event and script-object subobjects, then installs
     * CScriptEvent vtables for both base views.
     */
    CScriptEvent();

    /**
     * Constructs the script-event lane using one caller-supplied Lua
     * metatable/factory object plus three default Lua argument lanes.
     */
    explicit CScriptEvent(const LuaPlus::LuaObject& scriptFactory);

    ~CScriptEvent() override;

    [[nodiscard]]
    scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Loads `CTaskEvent` and `CScriptObject` base subobjects from archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves `CTaskEvent` and `CScriptObject` base subobjects into archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    static scfa::RType* sType;
  };

  class CScriptEventTypeInfo : public scfa::RType
  {
  public:
    /**
     * Registers `CScriptObject` reflected base at subobject offset `0x10`.
     */
    static void AddBase_CScriptObject(scfa::RType* typeInfo);

    /**
     * Registers `CTaskEvent` reflected base at subobject offset `0x00`.
     */
    static void AddBase_CTaskEvent(scfa::RType* typeInfo);

    ~CScriptEventTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;
  };

  /**
   * Resolves `_c_object` from Lua userdata/table payload and returns the
   * underlying CScriptObject pointer.
   */
  [[nodiscard]]
  CScriptObject* SCR_GetScriptObjectFromLuaObject(const LuaPlus::LuaObject& object);

  /**
   * Returns the `_c_object` userdata payload slot (`CScriptObject**`) for one
   * Lua game-object value, or `nullptr` when the payload is missing.
   */
  [[nodiscard]]
  CScriptObject** SCR_FromLua_CScriptObject(const LuaPlus::LuaObject& object);

  /**
   * Converts one Lua `_c_object` payload to `CScriptEvent*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CScriptEvent* SCR_FromLua_CScriptEvent(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Unit*` and raises Lua errors when
   * payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  Unit* SCR_FromLua_Unit(const LuaPlus::LuaObject& object);

  /**
   * Converts one Lua object to `Unit*` without throwing conversion errors:
   * returns null when the payload is missing or of a non-unit runtime type.
   */
  [[nodiscard]]
  Unit* SCR_GetUnitOptional(const LuaPlus::LuaObject& object);

  /**
   * Converts one Lua `_c_object` payload to `CUnitScriptTask*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CUnitScriptTask* SCR_FromLua_CUnitScriptTask(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `UnitWeapon*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  UnitWeapon* SCR_FromLua_UnitWeapon(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `UnitWeapon*`; raises Lua errors for missing payload or wrong runtime type,
   * and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  UnitWeapon* SCR_FromLua_UnitWeaponOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAimManipulator*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAimManipulator* SCR_FromLua_CAimManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CBoneEntityManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CBoneEntityManipulator*
  SCR_FromLua_CBoneEntityManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CBuilderArmManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CBuilderArmManipulator*
  SCR_FromLua_CBuilderArmManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CCollisionManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CCollisionManipulator* SCR_FromLua_CCollisionManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `IAniManipulator*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  IAniManipulator* SCR_FromLua_IAniManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `IAniManipulator*`; raises Lua errors for missing payload or wrong runtime
   * type, and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  IAniManipulator* SCR_FromLua_IAniManipulatorOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `IEffect*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  IEffect* SCR_FromLua_IEffect(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `IEffect*`; raises Lua errors for missing payload or wrong runtime type,
   * and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  IEffect* SCR_FromLua_IEffectOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CDecalHandle*`; raises Lua errors for missing payload or wrong runtime
   * type, and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  CDecalHandle* SCR_FromLua_CDecalHandleOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAnimationManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAnimationManipulator* SCR_FromLua_CAnimationManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CSlaveManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CSlaveManipulator* SCR_FromLua_CSlaveManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CThrustManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CThrustManipulator* SCR_FromLua_CThrustManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CSlideManipulator*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CSlideManipulator* SCR_FromLua_CSlideManipulator(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CollisionBeamEntity*` and raises Lua errors when payload is missing,
   * destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CollisionBeamEntity* SCR_FromLua_CollisionBeamEntity(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `MotorFallDown*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  MotorFallDown* SCR_FromLua_MotorFallDown(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CUnitCommand*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CUnitCommand* SCR_FromLua_CUnitCommand(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `HSound*`; raises Lua errors for missing payload or wrong runtime type, and
   * returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  HSound* SCR_FromLua_HSoundOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `HSound*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  HSound* SCR_FromLua_HSound(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CPathDebugger*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CPathDebugger* SCR_FromLua_CPathDebugger(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CDamage*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CDamage* SCR_FromLua_CDamage(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `UserEntity*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  UserEntity* SCR_FromLua_UserEntity(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `UserUnit*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  UserUnit* SCR_FromLua_UserUnit(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAiBrain*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAiBrain* SCR_FromLua_CAiBrain(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAiAttackerImpl*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAiAttackerImpl* SCR_FromLua_CAiAttackerImpl(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAiPersonality*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAiPersonality* SCR_FromLua_CAiPersonality(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CAiNavigatorImpl*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CAiNavigatorImpl* SCR_FromLua_CAiNavigatorImpl(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CPlatoon*`; raises Lua errors for missing payload or wrong runtime type,
   * and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  CPlatoon* SCR_FromLua_CPlatoonOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CPlatoon*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CPlatoon* SCR_FromLua_CPlatoon(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiBorder*` and raises Lua
   * errors for missing, destroyed, or type-mismatched game objects.
   */
  [[nodiscard]]
  CMauiBorder* SCR_FromLua_CMauiBorder(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiMesh*` and raises Lua
   * errors for missing, destroyed, or type-mismatched game objects.
   */
  [[nodiscard]]
  CMauiMesh* SCR_FromLua_CMauiMesh(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CDiscoveryService*` and raises
   * Lua errors for missing, destroyed, or type-mismatched game objects.
   */
  [[nodiscard]]
  CDiscoveryService* SCR_FromLua_CDiscoveryService(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CDiscoveryService*`; raises Lua errors for missing payload or wrong
   * runtime type, and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  CDiscoveryService* SCR_FromLua_CDiscoveryServiceOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMatchLobby*`; raises Lua errors for missing payload or wrong runtime
   * type, and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  CMatchLobby* SCR_FromLua_CMatchLobbyOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMatchLobby*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMatchLobby* SCR_FromLua_CMatchLobby(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CameraImpl*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CameraImpl* SCR_FromLua_CameraImpl(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CUIWorldView*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CUIWorldView* SCR_FromLua_CUIWorldView(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CUIWorldMesh*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CUIWorldMesh* SCR_FromLua_CUIWorldMesh(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiHistogram*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiHistogram* SCR_FromLua_CMauiHistogram(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CUIMapPreview*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CUIMapPreview* SCR_FromLua_CUIMapPreview(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiCursor*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiCursor* SCR_FromLua_CMauiCursor(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `ScriptedDecal*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  ScriptedDecal* SCR_FromLua_ScriptedDecal(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiItemList*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiItemList* SCR_FromLua_CMauiItemList(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiMovie*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiMovie* SCR_FromLua_CMauiMovie(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiScrollbar*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiScrollbar* SCR_FromLua_CMauiScrollbar(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiText*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiText* SCR_FromLua_CMauiText(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiControl*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiControl* SCR_FromLua_CMauiControl(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiEdit*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiEdit* SCR_FromLua_CMauiEdit(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiBitmap*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiBitmap* SCR_FromLua_CMauiBitmap(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiFrame*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiFrame* SCR_FromLua_CMauiFrame(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `CMauiLuaDragger*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  CMauiLuaDragger* SCR_FromLua_CMauiLuaDragger(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Entity*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  Entity* SCR_FromLua_Entity(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Entity*`; raises Lua errors for missing payload or wrong runtime type, and
   * returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  Entity* SCR_FromLua_EntityOpt(const LuaPlus::LuaObject& object);

  /**
   * Converts one Lua `_c_object` payload to `ReconBlip*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  ReconBlip* SCR_FromLua_ReconBlip(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Entity*` without raising Lua
   * errors; returns nullptr for missing, destroyed, or type-mismatched values.
   */
  [[nodiscard]]
  Entity* SCR_FromLuaNoError_Entity(const LuaPlus::LuaObject& object);

  /**
   * Converts one Lua `_c_object` payload to `Projectile*` and raises Lua
   * errors when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  Projectile* SCR_FromLua_Projectile(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Projectile*`; raises Lua errors for missing payload or wrong runtime type,
   * and returns nullptr for destroyed game objects.
   */
  [[nodiscard]]
  Projectile* SCR_FromLua_ProjectileOpt(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Converts one Lua `_c_object` payload to `Prop*` and raises Lua errors
   * when payload is missing, destroyed, or of the wrong runtime type.
   */
  [[nodiscard]]
  Prop* SCR_FromLua_Prop(const LuaPlus::LuaObject& object, LuaPlus::LuaState* state);

  /**
   * Builds an RTTI-aware `scfa::RRef` for a CScriptObject pointer.
   */
  [[nodiscard]]
  scfa::RRef SCR_MakeScriptObjectRef(CScriptObject* object);

  /**
   * Upcasts an arbitrary object reference to CScriptEvent and returns null
   * when cast fails.
   */
  [[nodiscard]]
  CScriptEvent* SCR_UpCastScriptEventUnsafe(const scfa::RRef& source);

  /**
   * Converts Lua payload object to CScriptEvent by chaining script-object
   * extraction and RTTI upcast.
   */
  [[nodiscard]]
  CScriptEvent* SCR_GetScriptEventFromLuaObject(const LuaPlus::LuaObject& object);

  /**
   * Pre-registers `CScriptEvent` reflected type metadata.
   */
  void register_CScriptEventTypeInfo();

} // namespace moho
