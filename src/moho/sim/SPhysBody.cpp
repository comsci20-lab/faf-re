// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SPhysBody.h"

#include <cstdint>
#include <cstdlib>
#include <limits>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/math/MathReflection.h"
#include "moho/math/QuaternionMath.h"
#include "moho/render/camera/VTransform.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  [[nodiscard]] moho::SPhysBodyTypeInfo* AcquireSPhysBodyTypeInfo()
  {
    static moho::SPhysBodyTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

namespace moho
{
  scfa::RType* SPhysBody::sType = nullptr;

  /**
   * Writes one `VTransform` view from body state by copying orientation and backing out world position from rotated
   * collision-offset.
   */
  VTransform* BuildTransformFromSPhysBody(
    VTransform* const outTransform,
    const SPhysBody* const body
  )
  {
    if (!outTransform || !body) {
      return outTransform;
    }

    moho::math::Vector3f rotatedOffset{};
    MultQuadVec(&rotatedOffset, &body->mCollisionOffset, &body->mOrientation);

    outTransform->orient_ = body->mOrientation;
    outTransform->pos_.x = body->mPos.x - rotatedOffset.x;
    outTransform->pos_.y = body->mPos.y - rotatedOffset.y;
    outTransform->pos_.z = body->mPos.z - rotatedOffset.z;
    return outTransform;
  }

  /**
   * Returns cached reflected type metadata for `SPhysBody`, resolving it
   * through RTTI lookup on first use.
   */
  scfa::RType* SPhysBody::StaticGetClass()
  {
    if (!sType) {
      sType = scfa::LookupRType(typeid(SPhysBody));
    }

    SCFA_ASSERT(sType != nullptr);
    return sType;
  }

  /**
   * Writes reciprocal lanes for one source vector (`1/x`, `1/y`, `1/z`) into
   * `out`.
   */
  [[nodiscard]] moho::math::Vector3f* ReciprocalVectorLanes(
    moho::math::Vector3f* const out,
    const moho::math::Vector3f* const source
  ) noexcept
  {
    out->x = 1.0f / source->x;
    out->y = 1.0f / source->y;
    out->z = 1.0f / source->z;
    return out;
  }

  /**
   * Initializes one body lane with identity/default runtime values and binds
   * the owning constants pointer.
   */
  [[nodiscard]] SPhysBody* InitializeSPhysBodyDefaults(
    SPhysBody* const body,
    SPhysConstants* const constants
  ) noexcept
  {
    body->mConstants = constants;
    body->mMass = 1.0f;
    body->mInvInertiaTensor.x = 1.0f;
    body->mInvInertiaTensor.y = 1.0f;
    body->mInvInertiaTensor.z = 1.0f;
    body->mCollisionOffset.x = 0.0f;
    body->mCollisionOffset.y = 0.0f;
    body->mCollisionOffset.z = 0.0f;
    body->mPos.x = 0.0f;
    body->mPos.y = 0.0f;
    body->mPos.z = 0.0f;
    body->mOrientation.w = 1.0f;
    body->mOrientation.x = 0.0f;
    body->mOrientation.y = 0.0f;
    body->mOrientation.z = 0.0f;
    body->mVelocity.x = 0.0f;
    body->mVelocity.y = 0.0f;
    body->mVelocity.z = 0.0f;
    body->mWorldImpulse.x = 0.0f;
    body->mWorldImpulse.y = 0.0f;
    body->mWorldImpulse.z = 0.0f;
    return body;
  }

  /**
   * Applies mass/inertia/collision-offset lanes from one params payload into a
   * body lane and recomputes inverse inertia tensor lanes.
   */
  [[nodiscard]] const SPhysBodyParams* ApplySPhysBodyParamsToBody(
    const SPhysBodyParams* const params,
    SPhysBody* const body
  ) noexcept
  {
    body->mCollisionOffset = params->collisionOffset;
    body->mMass = params->mass;

    const float massScale = params->mass;
    const moho::math::Vector3f scaledInertia{
      params->inertiaTensor.x * massScale, params->inertiaTensor.y * massScale, params->inertiaTensor.z * massScale
    };
    (void)ReciprocalVectorLanes(&body->mInvInertiaTensor, &scaledInertia);
    return params;
  }

  /**
   * Initializes one body from constants + physical params, seeding identity
   * orientation and zeroed position/velocity/impulse lanes.
   */
  SPhysBody::SPhysBody(
    SPhysConstants* const constants,
    const SPhysBodyParams& params
  )
    : mConstants(nullptr)
    , mMass(1.0f)
    , mInvInertiaTensor(1.0f, 1.0f, 1.0f)
    , mCollisionOffset(0.0f, 0.0f, 0.0f)
    , mPos(0.0f, 0.0f, 0.0f)
    , mOrientation(1.0f, 0.0f, 0.0f, 0.0f)
    , mVelocity(0.0f, 0.0f, 0.0f)
    , mWorldImpulse(0.0f, 0.0f, 0.0f)
  {
    (void)InitializeSPhysBodyDefaults(this, constants);
    (void)ApplySPhysBodyParamsToBody(&params, this);
  }

  /**
   * Copies incoming orientation, rotates the local collision offset into world orientation space, then stores world
   * position as offset plus transform translation lanes.
   */
  void SPhysBody::SetTransform(
    const VTransform& transform
  )
  {
    mOrientation = transform.orient_;

    moho::math::Vector3f rotatedOffset{};
    MultQuadVec(&rotatedOffset, &mCollisionOffset, &transform.orient_);

    mPos.x = rotatedOffset.x + transform.pos_.x;
    mPos.y = rotatedOffset.y + transform.pos_.y;
    mPos.z = rotatedOffset.z + transform.pos_.z;
  }

  /**
   * Projects `mWorldImpulse` onto orientation basis vectors, scales by inverse-inertia tensor lanes, then reconstructs
   * world-space impulse.
   */
  moho::math::Vector3f* SPhysBody::GetImpulse(
    moho::math::Vector3f* const out
  ) const
  {
    if (!out) {
      return nullptr;
    }

    const moho::VAxes3 axes(mOrientation);
    const moho::math::Vector3f& basisX = axes.vX;
    const moho::math::Vector3f& basisY = axes.vY;
    const moho::math::Vector3f& basisZ = axes.vZ;

    const moho::math::Vector3f& w = mWorldImpulse;
    const float impulseX = mInvInertiaTensor.x * (((w.x * basisX.x) + (w.y * basisX.y)) + (w.z * basisX.z));
    const float impulseY = mInvInertiaTensor.y * (((w.z * basisY.z) + (w.y * basisY.y)) + (w.x * basisY.x));
    const float impulseZ = mInvInertiaTensor.z * (((w.z * basisZ.z) + (w.y * basisZ.y)) + (w.x * basisZ.x));

    out->x = ((basisZ.x * impulseZ) + (basisY.x * impulseY)) + (basisX.x * impulseX);
    out->y = ((basisZ.y * impulseZ) + (basisY.y * impulseY)) + (basisX.y * impulseX);
    out->z = ((basisZ.z * impulseZ) + (basisY.z * impulseY)) + (basisX.z * impulseX);
    return out;
  }

  /**
   * Applies one world-space impulse at one world-space point to a body by updating linear velocity (inverse-mass scale,
   * `FLT_MAX` for zero mass) and accumulating angular world impulse via `cross(lever, impulse)`.
   */
  SPhysBody* ApplyWorldImpulseAtWorldPoint(
    SPhysBody* const body,
    const moho::math::Vector3f& worldImpulse,
    const moho::math::Vector3f& worldPoint
  )
  {
    // Inlined `moho::math::Vector3f` `worldImpulse / mMass`: a zero mass yields
    // the vector (FLT_MAX, FLT_MAX, FLT_MAX), not the impulse scaled by
    // FLT_MAX.
    float velocityDeltaX = std::numeric_limits<float>::max();
    float velocityDeltaY = std::numeric_limits<float>::max();
    float velocityDeltaZ = std::numeric_limits<float>::max();
    if (body->mMass != 0.0f) {
      const float inverseMass = 1.0f / body->mMass;
      velocityDeltaX = worldImpulse.x * inverseMass;
      velocityDeltaY = worldImpulse.y * inverseMass;
      velocityDeltaZ = worldImpulse.z * inverseMass;
    }

    body->mVelocity.x += velocityDeltaX;
    body->mVelocity.y += velocityDeltaY;
    body->mVelocity.z += velocityDeltaZ;

    const moho::math::Vector3f lever{
      worldPoint.x - body->mPos.x, worldPoint.y - body->mPos.y, worldPoint.z - body->mPos.z
    };

    body->mWorldImpulse.x += (lever.y * worldImpulse.z) - (lever.z * worldImpulse.y);
    body->mWorldImpulse.y += (lever.z * worldImpulse.x) - (lever.x * worldImpulse.z);
    body->mWorldImpulse.z += (lever.x * worldImpulse.y) - (lever.y * worldImpulse.x);
    return body;
  }

  /**
   * Applies one local-space impulse at one local-space point to this body's linear velocity and accumulated world
   * angular impulse.
   */
  void SPhysBody::AddLocalImpulse(
    const moho::math::Vector3f& localImpulse,
    const moho::math::Vector3f& localPoint
  )
  {
    VTransform transform{};
    BuildTransformFromSPhysBody(&transform, this);

    moho::math::Vector3f rotatedPoint{};
    MultQuadVec(&rotatedPoint, &localPoint, &transform.orient_);
    const moho::math::Vector3f worldPoint{
      rotatedPoint.x + transform.pos_.x, rotatedPoint.y + transform.pos_.y, rotatedPoint.z + transform.pos_.z
    };

    moho::math::Vector3f worldImpulse{};
    MultQuadVec(&worldImpulse, &localImpulse, &transform.orient_);
    (void)ApplyWorldImpulseAtWorldPoint(this, worldImpulse, worldPoint);
  }

  /**
   * Explicit-Euler free-fall step: accumulates `force/mass + mConstants-> mGravity` into `mVelocity` over `dt`,
   * midpoint-integrates `mPos` from the old/new velocity average, then tail-calls `IntegrateAngularImpulse`.
   */
  void SPhysBody::IntegrateFreefallStep(
    const moho::math::Vector3f& force,
    const float dt,
    const moho::math::Vector3f& angularImpulse
  )
  {
    const moho::math::Vector3f oldVelocity = mVelocity;
    const float dtOverMass = dt / mMass;

    mVelocity.x += (force.x * dtOverMass) + (mConstants->mGravity.x * dt);
    mVelocity.y += (force.y * dtOverMass) + (mConstants->mGravity.y * dt);
    mVelocity.z += (force.z * dtOverMass) + (mConstants->mGravity.z * dt);

    const float halfDt = dt * 0.5f;
    mPos.x += (mVelocity.x + oldVelocity.x) * halfDt;
    mPos.y += (mVelocity.y + oldVelocity.y) * halfDt;
    mPos.z += (mVelocity.z + oldVelocity.z) * halfDt;

    IntegrateAngularImpulse(angularImpulse, dt);
  }

  /**
   * Accumulates `angularImpulse * dt` into `mWorldImpulse`, rotates the midpoint-averaged accumulated impulse into
   * body-local space, scales it by `mInvInertiaTensor`.
   */
  void SPhysBody::IntegrateAngularImpulse(
    const moho::math::Vector3f& angularImpulse,
    const float dt
  )
  {
    const moho::math::Vector3f oldWorldImpulse = mWorldImpulse;
    mWorldImpulse.x += angularImpulse.x * dt;
    mWorldImpulse.y += angularImpulse.y * dt;
    mWorldImpulse.z += angularImpulse.z * dt;

    const float halfDt = dt * 0.5f;
    const moho::math::Vector3f avgWorldImpulse{
      (mWorldImpulse.x + oldWorldImpulse.x) * halfDt,
      (mWorldImpulse.y + oldWorldImpulse.y) * halfDt,
      (mWorldImpulse.z + oldWorldImpulse.z) * halfDt
    };

    const moho::math::Quaternionf conjugateOrientation = ConjugateQuat(mOrientation);
    moho::math::Vector3f localImpulse{};
    MultQuadVec(&localImpulse, &avgWorldImpulse, &conjugateOrientation);
    const moho::math::Vector3f scaledImpulse{
      mInvInertiaTensor.x * localImpulse.x, mInvInertiaTensor.y * localImpulse.y, mInvInertiaTensor.z * localImpulse.z
    };

    moho::math::Quaternionf deltaOrientation{};
    QuatFromAxisAngleVector(&deltaOrientation, scaledImpulse);

    // Preserve this integration lane's SSE accumulation order. The generic
    // product helper groups the same terms differently and changes sim bits.
    const moho::math::Quaternionf orientation = mOrientation;
    mOrientation.w =
      ((orientation.w * deltaOrientation.w - orientation.x * deltaOrientation.x) - orientation.y * deltaOrientation.y) -
      orientation.z * deltaOrientation.z;
    mOrientation.x =
      ((orientation.y * deltaOrientation.z + orientation.w * deltaOrientation.x) + orientation.x * deltaOrientation.w) -
      orientation.z * deltaOrientation.y;
    mOrientation.y =
      ((orientation.z * deltaOrientation.x + orientation.w * deltaOrientation.y) + orientation.y * deltaOrientation.w) -
      orientation.x * deltaOrientation.z;
    mOrientation.z =
      ((orientation.x * deltaOrientation.y + orientation.w * deltaOrientation.z) + orientation.z * deltaOrientation.w) -
      orientation.y * deltaOrientation.x;
    NormalizeQuatInPlace(&mOrientation);
  }

  SPhysBodyTypeInfo::SPhysBodyTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SPhysBody), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `SPhysBodyTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroySPhysBodyTypeInfoBody(
    SPhysBodyTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  SPhysBodyTypeInfo::~SPhysBodyTypeInfo()
  {
    DestroySPhysBodyTypeInfoBody(this);
  }

  const char* SPhysBodyTypeInfo::GetName() const
  {
    return "SPhysBody";
  }

  void SPhysBodyTypeInfo::Init()
  {
    size_ = sizeof(SPhysBody);
    scfa::RType::Init();
    Finish();
  }

  void register_SPhysBodyTypeInfo()
  {
    (void)AcquireSPhysBodyTypeInfo();
  }
} // namespace moho

namespace
{
  struct SPhysBodyBootstrap
  {
    SPhysBodyBootstrap()
    {
      moho::register_SPhysBodyTypeInfo();
    }
  };

  [[maybe_unused]] SPhysBodyBootstrap gSPhysBodyBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_SPhysBodyTypeInfo_dc3862,
  moho::register_SPhysBodyTypeInfo
)

namespace moho
{
  void SPhysBody::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    SPhysConstants* constants = nullptr;
    const scfa::RRef owner{};
    archive.ReadPointer(&constants, &owner);
    SPhysBody* const body = new SPhysBody();
    (void)InitializeSPhysBodyDefaults(body, constants);
    result.SetUnowned(scfa::MakeRRef(body), 0u);
  }

  void SPhysBody::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WritePointer(mConstants, scfa::TrackedPointerState::Unowned, scfa::RRef{});
    result.SetUnowned(0u);
  }

  struct SPhysBodySaveConstruct : scfa::SerSaveConstructHelper<SPhysBody>
  {};

  struct SPhysBodyConstruct : scfa::SerConstructHelper<SPhysBody>
  {};
} // namespace moho

namespace
{
  moho::SPhysBodySaveConstruct gSPhysBodySaveConstruct;

  moho::SPhysBodyConstruct gSPhysBodyConstruct;
} // namespace

namespace moho
{
  void SPhysBody::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->ReadFloat(&mMass);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mInvInertiaTensor, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mCollisionOffset, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mPos, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Quaternionf>(), &mOrientation, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mVelocity, nullOwner);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &mWorldImpulse, nullOwner);
  }

  void SPhysBody::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->WriteFloat(mMass);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mInvInertiaTensor, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mCollisionOffset, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mPos, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Quaternionf>(), &mOrientation, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mVelocity, nullOwner);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &mWorldImpulse, nullOwner);
  }
} // namespace moho

namespace moho
{
  struct SPhysBodySerializer : scfa::SerSaveLoadHelper<SPhysBody>
  {};
} // namespace moho

namespace
{
  moho::SPhysBodySerializer gSPhysBodySerializer;
} // namespace
