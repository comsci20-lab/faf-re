// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/sim/SPhysConstants.h"
#include "moho/math/Quaternion.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class VTransform;

  /**
   * One world-space ground-penetration sample: the contact point plus the
   * terrain elevation sampled under it. Produced by
   * `CUnitMotion::HandleGroundCollision` (per-sphere terrain overlap check)
   * and consumed by `SPhysBody::ApplyGroundCollisionResponse`.
   */
  struct GroundPenetrationSample
  {
    float x;
    float y;
    float z;
    float terrainElevation;
  };

  /**
   * Address owner:
   *
   * Packs mass, inertia-tensor, and collision-offset lanes used to construct
   * one `SPhysBody`.
   */
  struct SPhysBodyParams
  {
    float mass;
    moho::math::Vector3f inertiaTensor;
    moho::math::Vector3f collisionOffset;
  };

  /**
   * Address evidence:
   */
  struct SPhysBody
  {
    SCFA_TYPE_POOLED(
      SPhysBody
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    /**
     * Saves this object's members.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Loads this object's members.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    static scfa::RType* sType;

    SPhysBody() = default;

    /**
     * Reads the owning constants and builds a default body on them for an archive load, handed back unowned. Inlined
     * into `SerConstructHelper<SPhysBody>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the owning constants unowned.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    /**
     * Returns cached reflected type metadata for `SPhysBody`, resolving it
     * through RTTI lookup on first use.
     */
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Initializes one physics body from constants pointer + physical params,
     * seeding identity/default kinematic lanes before inverse-inertia setup.
     */
    SPhysBody(SPhysConstants* constants, const SPhysBodyParams& params);

    SPhysConstants* mConstants;
    float mMass;
    moho::math::Vector3f mInvInertiaTensor;
    moho::math::Vector3f mCollisionOffset;
    moho::math::Vector3f mPos;
    moho::math::Quaternionf mOrientation;
    moho::math::Vector3f mVelocity;
    moho::math::Vector3f mWorldImpulse;

    /**
     * Projects world impulse into body-axis space with inverse-inertia scaling,
     * then reconstructs the resulting world impulse vector.
     */
    moho::math::Vector3f* GetImpulse(moho::math::Vector3f* out) const;

    /**
     * Rotates one local impulse and local-application point into world space, updates linear velocity by inverse-mass
     * scaling, and accumulates angular world impulse via the position/impulse cross product.
     */
    void AddLocalImpulse(const moho::math::Vector3f& localImpulse, const moho::math::Vector3f& localPoint);

    /**
     * Copies orientation from transform input, rotates `mCollisionOffset`, and
     * stores world-space position as `rotatedOffset + transform.pos_`.
     */
    void SetTransform(const VTransform& transform);

    /**
     * One explicit-Euler free-fall step: accumulates `force/mass + mConstants ->mGravity` into `mVelocity` over `dt`,
     * midpoint-integrates `mPos` from the old/new velocity average.
     */
    void IntegrateFreefallStep(const moho::math::Vector3f& force, float dt, const moho::math::Vector3f& angularImpulse);

    /**
     * Accumulates `angularImpulse * dt` into `mWorldImpulse`, rotates the midpoint-averaged accumulated impulse into
     * body-local space, scales it by `mInvInertiaTensor`, converts the result to a delta rotation.
     */
    void IntegrateAngularImpulse(const moho::math::Vector3f& angularImpulse, float dt);
  };

  /**
   * Writes one `VTransform` view from body state by copying orientation and
   * backing out world position from rotated collision-offset.
   */
  VTransform* BuildTransformFromSPhysBody(VTransform* outTransform, const SPhysBody* body);

  class SPhysBodyTypeInfo final : public scfa::RType
  {
  public:
    SPhysBodyTypeInfo();

    ~SPhysBodyTypeInfo() override;

    [[nodiscard]] const char* GetName() const override;

    void Init() override;
  };

  void register_SPhysBodyTypeInfo();
} // namespace moho
