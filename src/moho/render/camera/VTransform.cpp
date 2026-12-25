// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "VTransform.h"

#include "moho/console/CConCommand.h"

#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/streams/BinaryReader.h"
#include "moho/math/QuaternionMath.h"
#include "moho/math/VMatrix4.h"
#include "moho/math/Vector3.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "platform/NanSign.h"

namespace
{
  [[nodiscard]] moho::VTransformTypeInfo& AcquireVTransformTypeInfo()
  {
    static moho::VTransformTypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  /**
   * Initializes orientation and translation lanes in binary storage order.
   */
  VTransform::VTransform(
    const moho::math::Vector3f& position,
    const moho::math::Quaternionf& orientation
  ) noexcept
    : orient_(orientation)
    , pos_(position)
  {}

  /**
   * Builds the upper-left 3x3 from the matrix's first three rows (stride 16),
   * then copies the translation lane (last row .xyz) verbatim into pos_.
   */
  VTransform::VTransform(
    const VMatrix4& matrix
  ) noexcept
  {
    // Lift the 3x3 rotation block out of the row-major matrix.
    const float m[3][3] = {
      {matrix.r[0].x, matrix.r[0].y, matrix.r[0].z},
      {matrix.r[1].x, matrix.r[1].y, matrix.r[1].z},
      {matrix.r[2].x, matrix.r[2].y, matrix.r[2].z},
    };

    // Standard rotation-matrix to quaternion conversion.
    const float trace = m[0][0] + m[1][1] + m[2][2];
    if (trace > 0.0f) {
      const float root = std::sqrt(trace + 1.0f);
      const float invHalfRoot = 0.5f / root;
      orient_.w = root * 0.5f;
      orient_.x = (m[2][1] - m[1][2]) * invHalfRoot;
      orient_.y = (m[0][2] - m[2][0]) * invHalfRoot;
      orient_.z = (m[1][0] - m[0][1]) * invHalfRoot;
    } else {
      // Pick the largest diagonal element to avoid numeric loss.
      static constexpr int kNext[3] = {1, 2, 0};
      int i = 0;
      if (m[1][1] > m[0][0]) {
        i = 1;
      }
      if (m[2][2] > m[i][i]) {
        i = 2;
      }
      const int j = kNext[i];
      const int k = kNext[j];

      const float root = std::sqrt((m[i][i] - m[j][j] - m[k][k]) + 1.0f);
      const float invHalfRoot = 0.5f / root;

      float quat[3]{};
      quat[i] = root * 0.5f;
      orient_.w = (m[k][j] - m[j][k]) * invHalfRoot;
      quat[j] = (m[j][i] + m[i][j]) * invHalfRoot;
      quat[k] = (m[k][i] + m[i][k]) * invHalfRoot;
      orient_.x = quat[0];
      orient_.y = quat[1];
      orient_.z = quat[2];
    }

    pos_.x = matrix.r[3].x;
    pos_.y = matrix.r[3].y;
    pos_.z = matrix.r[3].z;
  }

  // VTransform's copy constructor and copy assignment are inline in
  // VTransform.h.

  bool mem_InlineTransformCopy = true;
  TConVar<bool> gTConVar_mem_InlineTransformCopy(
    "mem_InlineTransformCopy",
    "Copy transforms with inline byte copies instead of the binary's out-of-line memcpy_s (same bytes).",
    &mem_InlineTransformCopy
  );

  /**
   * Materializes one matrix from this transform by forwarding to
   * `VMatrix4::Set(orient_, pos_)`.
   */
  VTransform::operator VMatrix4() const
  {
    VMatrix4 matrix{};
    matrix.Set(orient_, pos_);
    return matrix;
  }

  /**
   * Returns true when the translation or the orientation differs bit for bit,
   * translation first.
   */
  bool VTransform::Compare(
    const VTransform& rhs
  ) const noexcept
  {
    return pos_ != rhs.pos_ || orient_ != rhs.orient_;
  }

  /**
   * Returns the rigid-transform inverse: quaternion conjugate, then the negated translation rotated by that conjugate
   * via `moho::MultQuadVec`, the address-cited engine rotation helper.
   */
  VTransform VTransform::Inverse() const noexcept
  {
    VTransform inverted{};
    inverted.orient_.w = orient_.w;
    inverted.orient_.x = platform::Minus(orient_.x);
    inverted.orient_.y = platform::Minus(orient_.y);
    inverted.orient_.z = platform::Minus(orient_.z);

    const moho::math::Vector3f negatedPosition{
      platform::Minus(pos_.x),
      platform::Minus(pos_.y),
      platform::Minus(pos_.z),
    };
    MultQuadVec(&inverted.pos_, &negatedPosition, &inverted.orient_);
    return inverted;
  }

  /**
   * Rotates one input vector by orientation, adds translation, and writes
   * the transformed point to caller output.
   */
  moho::math::Vector3f* VTransform::Apply(
    const moho::math::Vector3f& source,
    moho::math::Vector3f* const outPoint
  ) const noexcept
  {
    if (outPoint == nullptr) {
      return nullptr;
    }

    moho::math::Vector3f rotated{};
    MultQuadVec(&rotated, &source, &orient_);
    outPoint->x = pos_.x + rotated.x;
    outPoint->y = pos_.y + rotated.y;
    outPoint->z = pos_.z + rotated.z;
    return outPoint;
  }

  /**
   * Composes transforms: the scalar term is positive in lane 0, so this is an ordinary scalar-first product.
   */
  VTransform VTransform::Compose(
    const VTransform& lhs,
    const VTransform& rhs
  ) noexcept
  {
    VTransform out{};

    // The z lane pairs `l.w*r.z` (not `r.w*l.z`) into its first sum, so it is
    // not `MultiplyQuat`'s (CAniPoseBone::Rotate's) grouping; on a
    // near-cancelling lane (a factory-held unit's yaw residual, replay 26935800
    // beat 453) the two land on different tiny values.
    const moho::math::Quaternionf& l = lhs.orient_;
    const moho::math::Quaternionf& r = rhs.orient_;
    out.orient_.w = ((l.w * r.w - l.x * r.x) - l.y * r.y) - l.z * r.z;
    out.orient_.x = ((l.z * r.y + l.w * r.x) + l.x * r.w) - l.y * r.z;
    out.orient_.y = ((l.x * r.z + l.w * r.y) + l.y * r.w) - l.z * r.x;
    out.orient_.z = ((l.y * r.x + l.w * r.z) + l.z * r.w) - l.x * r.y;

    moho::math::Vector3f rotatedPosition{};
    MultQuadVec(&rotatedPosition, &lhs.pos_, &rhs.orient_);
    out.pos_.x = rhs.pos_.x + rotatedPosition.x;
    out.pos_.y = rhs.pos_.y + rotatedPosition.y;
    out.pos_.z = rhs.pos_.z + rotatedPosition.z;
    return out;
  }

  /**
   * Initializes an identity fallback transform, then reads one full
   * transform payload from a binary reader into caller storage.
   */
  VTransform* VTransform::Load(
    scfa::BinaryReader* const reader,
    VTransform* const outTransform
  )
  {
    outTransform->orient_.w = 1.0f;
    outTransform->orient_.x = 0.0f;
    outTransform->orient_.y = 0.0f;
    outTransform->orient_.z = 0.0f;
    outTransform->pos_.x = 0.0f;
    outTransform->pos_.y = 0.0f;
    outTransform->pos_.z = 0.0f;

    *outTransform = reader->ReadFloats<VTransform>();
    return outTransform;
  }

  /**
   * Formats one 3D vector lane as `x=...,y=...,z=...`.
   */
  fa::string ToString(
    const moho::math::Vector3f& value
  )
  {
    return scfa::STR_Printf("x=%f,y=%f,z=%f", value.x, value.y, value.z);
  }

  /**
   * Formats one quaternion in scalar/vector form (`v=(x,y,z),s=w`).
   */
  fa::string ToString(
    const moho::math::Quaternionf& value
  )
  {
    const moho::math::Vector3f vectorLane{value.x, value.y, value.z};
    const fa::string vectorText = ToString(vectorLane);
    return scfa::STR_Printf("v=(%s),s=%f", vectorText.c_str(), value.w);
  }

  /**
   * Formats one transform as translation plus quaternion rotation text.
   */
  fa::string ToString(
    const VTransform& value
  )
  {
    const fa::string rotationText = ToString(value.orient_);
    const fa::string translationText = ToString(value.pos_);
    return scfa::STR_Printf("t=%s, r={%s}", translationText.c_str(), rotationText.c_str());
  }

  /**
   * Constructs and preregisters the `VTransform` reflection descriptor.
   */
  VTransformTypeInfo::VTransformTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(VTransform), this);
  }

  VTransformTypeInfo::~VTransformTypeInfo() = default;

  const char* VTransformTypeInfo::GetName() const
  {
    return "VTransform";
  }

  void VTransformTypeInfo::Init()
  {
    size_ = sizeof(VTransform);
    scfa::RType::Init();
    AddField<moho::math::Vector3f>("t", offsetof(VTransform, pos_));
    AddField<moho::math::Quaternionf>("r", offsetof(VTransform, orient_));
    Finish();
  }

  void VTransform::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    const scfa::RRef ownerRef{};
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &pos_, ownerRef);
    archive->Read(scfa::RTypeOf<moho::math::Quaternionf>(), &orient_, ownerRef);
  }

  void VTransform::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    const scfa::RRef ownerRef{};
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &pos_, ownerRef);
    archive->Write(scfa::RTypeOf<moho::math::Quaternionf>(), &orient_, ownerRef);
  }

  void register_VTransformTypeInfo()
  {
    (void)AcquireVTransformTypeInfo();
  }
} // namespace moho

scfa::RType* moho::VTransform::sType = nullptr;

namespace
{
  struct VTransformBootstrap
  {
    VTransformBootstrap()
    {
      moho::register_VTransformTypeInfo();
    }
  };

  [[maybe_unused]] VTransformBootstrap gVTransformBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_VTransformTypeInfo_2fd396,
  moho::register_VTransformTypeInfo
)

namespace moho
{
  struct VTransformSerializer : scfa::SerSaveLoadHelper<VTransform>
  {};
} // namespace moho

namespace
{
  moho::VTransformSerializer gVTransformSerializer;
} // namespace
