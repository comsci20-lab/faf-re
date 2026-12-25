// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/entity/ECollisionBeamEvent.h"
#include "moho/entity/Entity.h"
#include "moho/misc/WeakPtr.h"

namespace LuaPlus
{
  class LuaObject;
}

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  class IEffect;
  class Sim;
  class UnitWeapon;

  class CollisionBeamEntity : public Entity, public InstanceCounter<CollisionBeamEntity>
  {
  public:
    static scfa::RType* sType;

    /**
     * Returns cached reflected type metadata for `CollisionBeamEntity`,
     * resolving it through RTTI lookup on first use.
     */
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Constructs one collision-beam entity from Lua creation spec and launcher weapon.
     */
    CollisionBeamEntity(const LuaPlus::LuaObject& specObject, UnitWeapon* launcherWeapon);

    /**
     * Unlinks collision-beam weak/listener intrusive nodes, decrements instance
     * counter, and tears down base `Entity` state.
     */
    ~CollisionBeamEntity() override;

    /**
     * Returns a typed reflection reference pair for this collision-beam entity.
     */
    [[nodiscard]] scfa::RRef GetDerivedObjectRef() override;

    /**
     * Returns `this` to identify the runtime entity as a collision-beam owner.
     */
    [[nodiscard]] CollisionBeamEntity* IsCollisionBeam() override;

    /**
     * Returns the fixed collision-beam skeleton bone count.
     */
    [[nodiscard]] int GetBoneCount() const override;

    /**
     * Returns an identity local transform and extends local Z by current beam
     * length for bone index `1`.
     */
    [[nodiscard]] VTransform GetBoneLocalTransform(int boneIndex) const override;

    /**
     * Returns entity world transform lanes and extends translation by beam
     * length along oriented local +Z when `boneIndex != 0`.
     */
    [[nodiscard]] VTransform GetBoneWorldTransform(int boneIndex) const override;

    /**
     * Toggles collision-check processing for the beam entity.
     */
    void EnableCollisionCheck(bool enabled);

    /**
     * Executes one collision-check/update pass for the active beam link.
     */
    void CheckCollision();

    /**
     * Validates launcher/attach state, performs interval-gated collision checks,
     * and draws optional debug wireframe for active beam state.
     */
    int MotionTick() override;

    /**
     * Forwards base destroy flow, tears down active beam effect ownership, and
     * unlinks the effect weak-pointer lane from its owner chain.
     */
    void OnDestroy() override;

    /**
     * Reads construct payload (`Sim*`), allocates one `CollisionBeamEntity`,
     * and publishes it as an unowned construct result.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads base/entity listener state, weak links, and collision-check runtime
     * lanes from archive payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves base/entity listener state, weak links, and collision-check runtime
     * lanes to archive payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  protected:
    /**
     * Constructs one collision-beam entity for serializer construct paths.
     */
    explicit CollisionBeamEntity(Sim* ownerSim);

  public:
    WeakPtr<UnitWeapon> mLauncher;
    std::uint8_t mEnabled;
    std::uint8_t mCollisionListenerBound;
    std::int32_t mCollisionCheckTickCounter;
    ManyToOneBroadcaster_ECollisionBeamEvent mListener;
    float mSerializedBeamState;
    std::int32_t mCollisionCheckInterval;
    float mLastBeamLength;
    WeakPtr<IEffect> mEffect;
  };

  class CollisionBeamEntityTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Constructs and preregisters reflected RTTI ownership for `CollisionBeamEntity`.
     */
    CollisionBeamEntityTypeInfo();

    ~CollisionBeamEntityTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;

  private:
    /**
     * Adds `Entity` as reflected base metadata at offset `0`.
     */
    static void AddBase_Entity(scfa::RType* typeInfo);
  };

  /**
   * Materializes startup `CollisionBeamEntityTypeInfo` storage and installs
   * process-exit cleanup.
   */
  void register_CollisionBeamEntityTypeInfo();

  /**
   * Metatable factory for `CollisionBeamEntity`. Declared beside the type so
   * every translation unit naming `CScrLuaMetatableFactory<CollisionBeamEntity>`
   * uses this specialization rather than instantiating the primary template.
   */
  template <>
  class CScrLuaMetatableFactory<CollisionBeamEntity> final : public CScrLuaObjectFactory
  {
  public:
    static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    CScrLuaMetatableFactory();
    static CScrLuaMetatableFactory sInstance;
  };
} // namespace moho
