// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/math/MathReflection.h"
#include "moho/math/QuaternionMath.h"
#include "moho/math/Vector3f.h"
#include "legacy/math/X87Math.h"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <ctime>
#include <float.h>
#include <limits>
#include <typeinfo>

#include <Windows.h>

#include "scfa/gal/Matrix.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/sim/CRandomStream.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{

  /**
   * Appends one canonical `"x"/"y"/"z"` float-field trio to the current
   * reflection type at offsets `0/4/8` and returns the `z` field handle.
   */
  scfa::RField* RegisterXyzFloatReflectionFields(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    if (typeInfo == nullptr) {
      return nullptr;
    }

    typeInfo->AddField<float>("x", 0);
    typeInfo->AddField<float>("y", 4);
    return typeInfo->AddField<float>("z", 8);
  }

  /**
   * Appends one canonical `"x"/"y"` float-field pair to the current
   * reflection type at offsets `0/4` and returns the `y` field handle.
   */
  scfa::RField* RegisterXyFloatReflectionFields(
    scfa::RType* const typeInfo
  )
  {
    SCFA_ASSERT(typeInfo != nullptr);
    if (typeInfo == nullptr) {
      return nullptr;
    }

    typeInfo->AddField<float>("x", 0);
    return typeInfo->AddField<float>("y", 4);
  }

  /**
   * Compares two 3D points component-wise and returns true when all axis deltas
   * are within one `0.001f` absolute threshold.
   */
  [[nodiscard, maybe_unused]] bool PointsAreSimilarWithinEpsilon(
    const moho::math::Vector3f& lhs,
    const moho::math::Vector3f& rhs
  ) noexcept
  {
    constexpr float kAxisTolerance = 0.001f;
    return std::fabs(lhs.x - rhs.x) <= kAxisTolerance && std::fabs(lhs.y - rhs.y) <= kAxisTolerance &&
      std::fabs(lhs.z - rhs.z) <= kAxisTolerance;
  }
} // namespace

namespace moho
{
  /**
   * Seeds the process-global random stream from `_time64(0) ^ GetTickCount()`
   * entropy; the seeding constructor also clears the cached gaussian pair.
   */
  CRandomStream math_GlobalRandomStream(
    static_cast<std::uint32_t>(std::time(nullptr)) ^ static_cast<std::uint32_t>(::GetTickCount())
  );

  std::mutex math_GlobalRandomMutex;

  VMatrix4 VMatrix4::NaN{};

  /**
   * Returns one process-global random sample in `[0, scale)` using the
   * shared MT stream.
   */
  double MathGlobalRandomUnitScaled(
    const float scale
  )
  {
    std::lock_guard<std::mutex> randomLock(math_GlobalRandomMutex);
    const float unit = CMersenneTwister::ToUnitFloat(math_GlobalRandomStream.twister.NextUInt32());
    return static_cast<double>(unit * scale);
  }

  /**
   * Returns one process-global random sample in `[0, 1)` using the shared
   * MT stream under `math_GlobalRandomMutex`.
   */
  double MathGlobalRandomUnitSafe()
  {
    std::lock_guard<std::mutex> randomLock(math_GlobalRandomMutex);
    const float unit = CMersenneTwister::ToUnitFloat(math_GlobalRandomStream.twister.NextUInt32());
    return static_cast<double>(unit);
  }

  /**
   * Returns one process-global random sample in `[minValue, maxValue)` using
   * the shared MT stream.
   */
  double MathGlobalRandomRange(
    const float minValue,
    const float maxValue
  )
  {
    std::lock_guard<std::mutex> randomLock(math_GlobalRandomMutex);
    const float unit = CMersenneTwister::ToUnitFloat(math_GlobalRandomStream.twister.NextUInt32());
    return static_cast<double>(minValue + (maxValue - minValue) * unit);
  }

  /**
   * Converts Euler roll/pitch/yaw lanes into one quaternion orientation.
   */
  moho::math::Quaternionf EulerToQuaternion(
    const VEulers3& orientation
  )
  {
    const float halfRoll = orientation.r * 0.5f;
    const float halfPitch = orientation.p * 0.5f;
    const float halfYaw = orientation.y * 0.5f;

    const float rollCos = fa::cos(halfRoll);
    const float rollSin = fa::sin(halfRoll);
    const float pitchCos = fa::cos(halfPitch);
    const float pitchSin = fa::sin(halfPitch);
    const float yawCos = fa::cos(halfYaw);
    const float yawSin = fa::sin(halfYaw);

    // then roll about Z. Preserve the two quaternion products instead of
    // rearranging their terms into an Euler formula for different axes.
    const moho::math::Quaternionf yawRotation{yawCos, 0.0f, yawSin, 0.0f};
    const moho::math::Quaternionf pitchRotation{pitchCos, pitchSin, 0.0f, 0.0f};
    const moho::math::Quaternionf rollRotation{rollCos, 0.0f, 0.0f, rollSin};
    return MultiplyQuat(MultiplyQuat(yawRotation, pitchRotation), rollRotation);
  }

  /**
   * Expands quaternion lanes into a 3x3 orthonormal basis.
   */
  VAxes3::VAxes3(
    const moho::math::Quaternionf& orientation
  )
  {
    // The three rows of the rotation matrix the quaternion denotes - exactly
    // `VMatrix4::Set`'s rotation block, r[0]->vX, r[1]->vY, r[2]->vZ, which is
    // the consistency check that both are right.
    //
    // This was previously written one lane out of step, with `.x` as the
    // scalar.
    const float twoW = orientation.w * 2.0f;
    const float twoX = orientation.x * 2.0f;
    const float twoY = orientation.y * 2.0f;
    const float twoZ = orientation.z * 2.0f;

    const float xx = twoX * orientation.x;
    const float yy = twoY * orientation.y;
    const float zz = twoZ * orientation.z;
    const float xw = twoW * orientation.x;
    const float wy = twoW * orientation.y;
    const float wz = twoW * orientation.z;
    const float xy = twoY * orientation.x;
    const float xz = twoZ * orientation.x;
    const float yz = twoZ * orientation.y;

    vX.x = 1.0f - (zz + yy);
    vX.y = wz + xy;
    vX.z = xz - wy;

    vY.x = xy - wz;
    vY.y = 1.0f - (zz + xx);
    vY.z = yz + xw;

    vZ.x = wy + xz;
    vZ.y = yz - xw;
    vZ.z = 1.0f - (yy + xx);
  }

  /**
   * Converts roll/pitch/yaw Euler lanes to quaternion and then expands that
   * quaternion into one orthonormal basis matrix.
   */
  VAxes3::VAxes3(
    const VEulers3& orientation
  )
    : VAxes3(EulerToQuaternion(orientation))
  {}

  /**
   * Rebuilds the basis from cross products so axes remain orthogonal and unit-length (`vX = normalize(vY x vZ)`,
   * `vZ = normalize(vX x vY)`, `vY = vZ x vX`).
   */
  void VAxes3::OrthoNormalize()
  {
    vX.x = (vZ.z * vY.y) - (vZ.y * vY.z);
    vX.y = (vZ.x * vY.z) - (vY.x * vZ.z);
    vX.z = (vY.x * vZ.y) - (vZ.x * vY.y);
    (void)moho::math::Vector3f::Normalize(&vX);

    vZ.x = (vX.y * vY.z) - (vX.z * vY.y);
    vZ.y = (vY.x * vX.z) - (vX.x * vY.z);
    vZ.z = (vX.x * vY.y) - (vY.x * vX.y);
    (void)moho::math::Vector3f::Normalize(&vZ);

    vY.x = (vZ.y * vX.z) - (vZ.z * vX.y);
    vY.y = (vZ.z * vX.x) - (vZ.x * vX.z);
    vY.z = (vZ.x * vX.y) - (vZ.y * vX.x);
  }

  fa::string ToString(const moho::math::Vector3f& value);

  /**
   * Formats one basis as `X=(...) Y=(...) Z=(...)` using the existing vector
   * lane formatter.
   */
  fa::string ToString(
    const VAxes3& value
  )
  {
    const fa::string zText = ToString(value.vZ);
    const fa::string yText = ToString(value.vY);
    const fa::string xText = ToString(value.vX);
    return scfa::STR_Printf("X=(%s) Y=(%s) Z=(%s)", xText.c_str(), yText.c_str(), zText.c_str());
  }

  /**
   * Returns a reference to the lazy-initialized identity `VAxes3`. The matrix
   * is latched on first call via a single-bit init guard so the constant is
   * written only once regardless of call frequency.
   */
  template <>
  const VAxes3& Identity<VAxes3>()
  {
    static bool sInitialized = false;
    static VAxes3 sIdentity{};

    if (!sInitialized) {
      sInitialized = true;
      sIdentity.vX = moho::math::Vector3f{1.0f, 0.0f, 0.0f};
      sIdentity.vY = moho::math::Vector3f{0.0f, 1.0f, 0.0f};
      sIdentity.vZ = moho::math::Vector3f{0.0f, 0.0f, 1.0f};
    }

    return sIdentity;
  }

  AxisAlignedBox3fTypeInfo::AxisAlignedBox3fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::AxisAlignedBox3f), this);
  }

  AxisAlignedBox3fTypeInfo::~AxisAlignedBox3fTypeInfo() = default;

  const char* AxisAlignedBox3fTypeInfo::GetName() const
  {
    return "AxisAlignedBox3f";
  }

  void AxisAlignedBox3fTypeInfo::Init()
  {
    size_ = sizeof(moho::math::AxisAlignedBox3f);
    scfa::RType::Init();
    AddBlueprintAxisAlignedBox3f();
    Finish();
  }

  Vector2iTypeInfo::Vector2iTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Vector2i), this);
  }

  Vector2iTypeInfo::~Vector2iTypeInfo() = default;

  const char* Vector2iTypeInfo::GetName() const
  {
    return "Vector2i";
  }

  void Vector2iTypeInfo::Init()
  {
    size_ = sizeof(Vector2i);
    scfa::RType::Init();
    AddField<int>("x", offsetof(Vector2i, x));
    AddField<int>("y", offsetof(Vector2i, y));
    Finish();
  }

  Vector3iTypeInfo::Vector3iTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Vector3i), this);
  }

  Vector3iTypeInfo::~Vector3iTypeInfo() = default;

  const char* Vector3iTypeInfo::GetName() const
  {
    return "Vector3i";
  }

  void Vector3iTypeInfo::Init()
  {
    size_ = sizeof(Vector3i);
    scfa::RType::Init();
    AddField<int>("x", offsetof(Vector3i, x));
    AddField<int>("y", offsetof(Vector3i, y));
    AddField<int>("z", offsetof(Vector3i, z));
    Finish();
  }

  Vector2fTypeInfo::Vector2fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Vector2<float>), this);
  }

  Vector2fTypeInfo::~Vector2fTypeInfo() = default;

  const char* Vector2fTypeInfo::GetName() const
  {
    return "Vector2f";
  }

  void Vector2fTypeInfo::Init()
  {
    size_ = sizeof(Vector2f);
    scfa::RType::Init();
    (void)RegisterXyFloatReflectionFields(this);
    Finish();
  }

  Vector3fTypeInfo::Vector3fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Vector3<float>), this);
  }

  Vector3fTypeInfo::~Vector3fTypeInfo() = default;

  const char* Vector3fTypeInfo::GetName() const
  {
    return "Vector3f";
  }

  void Vector3fTypeInfo::Init()
  {
    size_ = sizeof(Vector3f);
    scfa::RType::Init();
    RegisterXyzFloatReflectionFields(this);
    Finish();
  }

  Vector4fTypeInfo::Vector4fTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(Vector4f), this);
  }

  Vector4fTypeInfo::~Vector4fTypeInfo() = default;

  const char* Vector4fTypeInfo::GetName() const
  {
    return "Vector4f";
  }

  void Vector4fTypeInfo::Init()
  {
    size_ = sizeof(Vector4f);
    scfa::RType::Init();
    AddField<float>("x", offsetof(Vector4f, x));
    AddField<float>("y", offsetof(Vector4f, y));
    AddField<float>("z", offsetof(Vector4f, z));
    AddField<float>("w", offsetof(Vector4f, w));
    Finish();
  }

  QuaternionfTypeInfo::QuaternionfTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(moho::math::Quaternion<float>), this);
  }

  QuaternionfTypeInfo::~QuaternionfTypeInfo() = default;

  const char* QuaternionfTypeInfo::GetName() const
  {
    return "Quaternionf";
  }

  void QuaternionfTypeInfo::Init()
  {
    size_ = sizeof(Quaternionf);
    scfa::RType::Init();
    AddField<float>("w", offsetof(Quaternionf, w));
    AddField<float>("x", offsetof(Quaternionf, x));
    AddField<float>("y", offsetof(Quaternionf, y));
    AddField<float>("z", offsetof(Quaternionf, z));
    Finish();
  }

  VEulers3TypeInfo::VEulers3TypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(VEulers3), this);
  }

  VEulers3TypeInfo::~VEulers3TypeInfo() = default;

  const char* VEulers3TypeInfo::GetName() const
  {
    return "VEulers3";
  }

  void VEulers3TypeInfo::Init()
  {
    size_ = sizeof(VEulers3);
    scfa::RType::Init();
    // Rename each field immediately; The returned RField* points into
    // `fields_`, so it only stays valid until the next AddField* grows that
    // vector. Holding all three and renaming afterwards writes through two
    // dangling pointers - and because an RField begins with mName, that write
    // lands on the freed block's free-list link.
    if (scfa::RField* const roll = AddField<float>("r", offsetof(VEulers3, r))) {
      roll->mName = "Roll";
    }
    if (scfa::RField* const pitch = AddField<float>("p", offsetof(VEulers3, p))) {
      pitch->mName = "Pitch";
    }
    if (scfa::RField* const yaw = AddField<float>("y", offsetof(VEulers3, y))) {
      yaw->mName = "Yaw";
    }
    Finish();
  }

  VAxes3TypeInfo::VAxes3TypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(VAxes3), this);
  }

  VAxes3TypeInfo::~VAxes3TypeInfo() = default;

  const char* VAxes3TypeInfo::GetName() const
  {
    return "VAxes3";
  }

  void VAxes3TypeInfo::Init()
  {
    size_ = sizeof(VAxes3);
    scfa::RType::Init();
    AddField<moho::math::Vector3f>("vX", offsetof(VAxes3, vX));
    AddField<moho::math::Vector3f>("vY", offsetof(VAxes3, vY));
    AddField<moho::math::Vector3f>("vZ", offsetof(VAxes3, vZ));
    Finish();
  }

  /**
   * Builds one orthonormal basis from a reference up vector and a forward
   * vector.
   */
  void VEC_LookAt(
    const moho::math::Vector3f& up,
    const moho::math::Vector3f& forwardInput,
    VAxes3* const axes
  )
  {
    const float forwardLengthSq =
      (forwardInput.x * forwardInput.x) + (forwardInput.y * forwardInput.y) + (forwardInput.z * forwardInput.z);
    if (!(forwardLengthSq > 0.0f)) {
      return;
    }

    const float forwardLength = std::sqrtf(forwardLengthSq);
    float forwardX = std::numeric_limits<float>::max();
    float forwardY = std::numeric_limits<float>::max();
    float forwardZ = std::numeric_limits<float>::max();
    if (forwardLength != 0.0f) {
      const float reciprocalForwardLength = 1.0f / forwardLength;
      forwardX = forwardInput.x * reciprocalForwardLength;
      forwardY = forwardInput.y * reciprocalForwardLength;
      forwardZ = forwardInput.z * reciprocalForwardLength;
    }

    const float rightX = (up.y * forwardZ) - (up.z * forwardY);
    const float rightY = (up.z * forwardX) - (up.x * forwardZ);
    const float rightZ = (up.x * forwardY) - (up.y * forwardX);
    const float rightLengthSq = ((rightY * rightY) + (rightZ * rightZ)) + (rightX * rightX);
    float basisX = std::numeric_limits<float>::max();
    float basisY = std::numeric_limits<float>::max();
    float basisZ = std::numeric_limits<float>::max();
    if (rightLengthSq > 0.0f) {
      // The length is the square root of that same sum, and the `1/len`
      // reciprocal multiplies each lane.
      const float rightLength = std::sqrtf(rightLengthSq);
      if (rightLength != 0.0f) {
        const float reciprocalRightLength = 1.0f / rightLength;
        basisX = rightX * reciprocalRightLength;
        basisY = rightY * reciprocalRightLength;
        basisZ = rightZ * reciprocalRightLength;
      }
    } else {
      // Up collinear with forward. The alternate right axis goes through
      // NormalizeVectorInto, which sums (x + y) + z and yields zero (not
      // FLT_MAX) for a zero or NaN length.
      const moho::math::Vector3f fallbackRight{
        (forwardZ * forwardZ) - ((-0.0f - forwardX) * forwardY),
        ((-0.0f - forwardX) * forwardX) - (forwardY * forwardZ),
        (forwardY * forwardY) - (forwardZ * forwardX),
      };
      moho::math::Vector3f basis{};
      (void)NormalizeVectorInto(&basis, fallbackRight);
      basisX = basis.x;
      basisY = basis.y;
      basisZ = basis.z;
    }

    axes->vX.x = basisX;
    axes->vX.y = basisY;
    axes->vX.z = basisZ;
    axes->vY.x = (basisZ * forwardY) - (basisY * forwardZ);
    axes->vY.y = (forwardZ * basisX) - (basisZ * forwardX);
    axes->vY.z = (basisY * forwardX) - (forwardY * basisX);
    axes->vZ.x = forwardX;
    axes->vZ.y = forwardY;
    axes->vZ.z = forwardZ;
  }

  VMatrix4TypeInfo::VMatrix4TypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(VMatrix4), this);
  }

  VMatrix4TypeInfo::~VMatrix4TypeInfo() = default;

  const char* VMatrix4TypeInfo::GetName() const
  {
    return "VMatrix4";
  }

  void VMatrix4TypeInfo::Init()
  {
    size_ = sizeof(VMatrix4);
    scfa::RType::Init();
    Finish();
  }

  void VMatrix4::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (archive == nullptr) {
      return;
    }

    for (int row = 0; row < 4; ++row) {
      float* const rowData = &r[row].x;
      for (int col = 0; col < 4; ++col) {
        archive->ReadFloat(&rowData[col]);
      }
    }
  }

  void VMatrix4::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    SCFA_ASSERT(archive != nullptr);
    if (archive == nullptr) {
      return;
    }

    for (int row = 0; row < 4; ++row) {
      const float* const rowData = &r[row].x;
      for (int col = 0; col < 4; ++col) {
        archive->WriteFloat(rowData[col]);
      }
    }
  }

  /**
   * Expands quaternion lanes into the matrix 3x3 rotation block and writes translation into row 3 with homogeneous w
   * set to 1. Ordinary scalar-first quaternion: `.w` is the scalar, `(.x,.y,.z)` the imaginary lanes.
   */
  void VMatrix4::Set(
    const moho::math::Quaternionf& quat,
    const moho::math::Vector3f& vec
  )
  {
    const float twoX = quat.x * 2.0f;
    const float twoY = quat.y * 2.0f;
    const float twoZ = quat.z * 2.0f;
    const float twoW = quat.w * 2.0f;

    const float xx2 = twoX * quat.x;
    const float yy2 = twoY * quat.y;
    const float zz2 = twoZ * quat.z;
    const float xy2 = twoY * quat.x;
    const float xz2 = twoZ * quat.x;
    const float yz2 = twoZ * quat.y;
    const float xw2 = twoW * quat.x;
    const float wy2 = twoW * quat.y;
    const float wz2 = twoW * quat.z;

    r[0].x = 1.0f - (zz2 + yy2);
    r[0].y = wz2 + xy2;
    r[0].z = xz2 - wy2;
    r[0].w = 0.0f;
    r[1].x = xy2 - wz2;
    r[1].y = 1.0f - (zz2 + xx2);
    r[1].z = yz2 + xw2;
    r[1].w = 0.0f;
    r[2].x = wy2 + xz2;
    r[2].y = yz2 - xw2;
    r[2].z = 1.0f - (yy2 + xx2);
    r[2].w = 0.0f;
    r[3].x = vec.x;
    r[3].y = vec.y;
    r[3].z = vec.z;
    r[3].w = 1.0f;
  }

  /**
   * Computes one affine 4x3 matrix composition (`rhs * lhs`) and writes x/y/z
   * lanes for all rows into `out`.
   */
  void VEC_Mul4x3(
    const VMatrix4& lhs,
    VMatrix4& out,
    const VMatrix4& rhs
  )
  {
    const float lhs00 = lhs.r[0].x;
    const float lhs01 = lhs.r[0].y;
    const float lhs02 = lhs.r[0].z;
    const float lhs10 = lhs.r[1].x;
    const float lhs11 = lhs.r[1].y;
    const float lhs12 = lhs.r[1].z;
    const float lhs20 = lhs.r[2].x;
    const float lhs21 = lhs.r[2].y;
    const float lhs22 = lhs.r[2].z;
    const float lhs30 = lhs.r[3].x;
    const float lhs31 = lhs.r[3].y;
    const float lhs32 = lhs.r[3].z;

    out.r[0].x = (rhs.r[0].z * lhs20) + (rhs.r[0].y * lhs10) + (rhs.r[0].x * lhs00);
    out.r[0].y = (rhs.r[0].z * lhs21) + (rhs.r[0].y * lhs11) + (rhs.r[0].x * lhs01);
    out.r[0].z = (rhs.r[0].z * lhs22) + (rhs.r[0].y * lhs12) + (rhs.r[0].x * lhs02);

    out.r[1].x = (rhs.r[1].z * lhs20) + (rhs.r[1].y * lhs10) + (rhs.r[1].x * lhs00);
    out.r[1].y = (rhs.r[1].z * lhs21) + (rhs.r[1].y * lhs11) + (rhs.r[1].x * lhs01);
    out.r[1].z = (rhs.r[1].z * lhs22) + (rhs.r[1].y * lhs12) + (rhs.r[1].x * lhs02);

    out.r[2].x = (rhs.r[2].z * lhs20) + (rhs.r[2].y * lhs10) + (rhs.r[2].x * lhs00);
    out.r[2].y = (rhs.r[2].z * lhs21) + (rhs.r[2].y * lhs11) + (rhs.r[2].x * lhs01);
    out.r[2].z = (rhs.r[2].z * lhs22) + (rhs.r[2].y * lhs12) + (rhs.r[2].x * lhs02);

    out.r[3].x = ((rhs.r[3].z * lhs20) + (rhs.r[3].y * lhs10) + (rhs.r[3].x * lhs00)) + lhs30;
    out.r[3].y = ((rhs.r[3].z * lhs21) + (rhs.r[3].y * lhs11) + (rhs.r[3].x * lhs01)) + lhs31;
    out.r[3].z = ((rhs.r[3].z * lhs22) + (rhs.r[3].y * lhs12) + (rhs.r[3].x * lhs02)) + lhs32;
  }

  void register_AxisAlignedBox3fTypeInfo()
  {
    static AxisAlignedBox3fTypeInfo sInstance;
  }

  void register_Vector2iTypeInfo()
  {
    static Vector2iTypeInfo sInstance;
  }

  void register_Vector3iTypeInfo()
  {
    static Vector3iTypeInfo sInstance;
  }

  void register_Vector2fTypeInfo()
  {
    static Vector2fTypeInfo sInstance;
  }

  void register_Vector3fTypeInfo()
  {
    static Vector3fTypeInfo sInstance;
  }

  void register_Vector4fTypeInfo()
  {
    static Vector4fTypeInfo sInstance;
  }

  void register_QuaternionfTypeInfo()
  {
    static QuaternionfTypeInfo sInstance;
  }

  void register_VEulers3TypeInfo()
  {
    static VEulers3TypeInfo sInstance;
  }

  void register_VAxes3TypeInfo()
  {
    static VAxes3TypeInfo sInstance;
  }

  void register_VMatrix4NaN()
  {
    const float nanValue = std::numeric_limits<float>::quiet_NaN();
    for (int row = 0; row < 4; ++row) {
      float* const rowData = &VMatrix4::NaN.r[row].x;
      for (int col = 0; col < 4; ++col) {
        rowData[col] = nanValue;
      }
    }
  }

  void register_VMatrix4TypeInfo()
  {
    static VMatrix4TypeInfo sInstance;
  }

} // namespace moho

namespace
{
  struct MathReflectionBootstrap
  {
    MathReflectionBootstrap()
    {
      (void)moho::register_AxisAlignedBox3fTypeInfo();
      (void)moho::register_Vector2iTypeInfo();
      (void)moho::register_Vector3iTypeInfo();
      (void)moho::register_Vector2fTypeInfo();
      (void)moho::register_Vector3fTypeInfo();
      (void)moho::register_Vector4fTypeInfo();
      (void)moho::register_QuaternionfTypeInfo();
      (void)moho::register_VEulers3TypeInfo();
      (void)moho::register_VAxes3TypeInfo();
      moho::register_VMatrix4NaN();
      moho::register_VMatrix4TypeInfo();
    }
  };

  [[maybe_unused]] MathReflectionBootstrap gMathReflectionBootstrap;
} // namespace

// global_mode_sse2, global_compat_flag and SetSse2Mode (func_SetSSE2) are
// defined in legacy/math/X87Math.cpp, next to the helpers that read the lane.

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_AxisAlignedBox3fTypeInfo_e3917f,
  moho::register_AxisAlignedBox3fTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_Vector2iTypeInfo_e3917f,
  moho::register_Vector2iTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_Vector3iTypeInfo_e3917f,
  moho::register_Vector3iTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_Vector2fTypeInfo_e3917f,
  moho::register_Vector2fTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_Vector3fTypeInfo_e3917f,
  moho::register_Vector3fTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_Vector4fTypeInfo_e3917f,
  moho::register_Vector4fTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_QuaternionfTypeInfo_e3917f,
  moho::register_QuaternionfTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_VEulers3TypeInfo_e3917f,
  moho::register_VEulers3TypeInfo
)
SCFA_PREREGISTER_INIT(
  register_VAxes3TypeInfo_e3917f,
  moho::register_VAxes3TypeInfo
)
SCFA_PREREGISTER_INIT(
  register_VMatrix4TypeInfo_e3917f,
  moho::register_VMatrix4TypeInfo
)

namespace moho
{
  struct VMatrix4Serializer : scfa::SerSaveLoadHelper<VMatrix4>
  {};
} // namespace moho

namespace
{
  moho::VMatrix4Serializer gVMatrix4Serializer;
} // namespace

namespace moho
{
  void VAxes3::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (archive == nullptr || static_cast<const void*>(this) == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &vX, ownerRef);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &vY, ownerRef);
    archive->Read(scfa::RTypeOf<moho::math::Vector3f>(), &vZ, ownerRef);
  }

  void VAxes3::MemberSerialize(
    scfa::WriteArchive* const archive
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (archive == nullptr || static_cast<const void*>(this) == nullptr) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &vX, ownerRef);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &vY, ownerRef);
    archive->Write(scfa::RTypeOf<moho::math::Vector3f>(), &vZ, ownerRef);
  }
} // namespace moho

namespace moho
{
  struct VAxes3Serializer : scfa::SerSaveLoadHelper<VAxes3>
  {};
} // namespace moho

namespace
{
  moho::VAxes3Serializer gVAxes3Serializer;
} // namespace

namespace moho::math
{
  /**
   * Reads `x`, `y`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector2i>::Deserialize`.
   */
  template <>
  void IVector2<int>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadInt(&x);
    archive->ReadInt(&y);
  }

  /**
   * Writes `x`, `y`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector2i>::Serialize`.
   */
  template <>
  void IVector2<int>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteInt(x);
    archive->WriteInt(y);
  }

  /**
   * Reads `x`, `y`, `z`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector3i>::Deserialize`.
   */
  template <>
  void IVector3<int>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadInt(&x);
    archive->ReadInt(&y);
    archive->ReadInt(&z);
  }

  /**
   * Writes `x`, `y`, `z`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector3i>::Serialize`.
   */
  template <>
  void IVector3<int>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteInt(x);
    archive->WriteInt(y);
    archive->WriteInt(z);
  }

  /**
   * Reads `x`, `y`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector2f>::Deserialize`.
   */
  template <>
  void Vector2<float>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&x);
    archive->ReadFloat(&y);
  }

  /**
   * Writes `x`, `y`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector2f>::Serialize`.
   */
  template <>
  void Vector2<float>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(x);
    archive->WriteFloat(y);
  }

  /**
   * Reads `x`, `y`, `z`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector3f>::Deserialize`.
   */
  template <>
  void Vector3<float>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&x);
    archive->ReadFloat(&y);
    archive->ReadFloat(&z);
  }

  /**
   * Writes `x`, `y`, `z`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Vector3f>::Serialize`.
   */
  template <>
  void Vector3<float>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(x);
    archive->WriteFloat(y);
    archive->WriteFloat(z);
  }

  /**
   * Reads `x`, `y`, `z`, then `w`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Quaternionf>::Deserialize`.
   */
  template <>
  void Quaternion<float>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&x);
    archive->ReadFloat(&y);
    archive->ReadFloat(&z);
    archive->ReadFloat(&w);
  }

  /**
   * Writes `x`, `y`, `z`, then `w`. Inlined into
   * `scfa::SerSaveLoadHelper<moho::math::Quaternionf>::Serialize`.
   */
  template <>
  void Quaternion<float>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(x);
    archive->WriteFloat(y);
    archive->WriteFloat(z);
    archive->WriteFloat(w);
  }
} // namespace moho::math

namespace moho
{
  void Vector4f::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&x);
    archive->ReadFloat(&y);
    archive->ReadFloat(&z);
    archive->ReadFloat(&w);
  }

  void Vector4f::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(x);
    archive->WriteFloat(y);
    archive->WriteFloat(z);
    archive->WriteFloat(w);
  }

  void VEulers3::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&r);
    archive->ReadFloat(&p);
    archive->ReadFloat(&y);
  }

  void VEulers3::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(r);
    archive->WriteFloat(p);
    archive->WriteFloat(y);
  }
} // namespace moho

namespace moho::math
{
  /**
   * Loads `Min` and `Max` vector lanes in archive order.
   */
  template <>
  void AxisAlignedBox3<float>::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    archive->ReadFloat(&Min.x);
    archive->ReadFloat(&Min.y);
    archive->ReadFloat(&Min.z);
    archive->ReadFloat(&Max.x);
    archive->ReadFloat(&Max.y);
    archive->ReadFloat(&Max.z);
  }

  /**
   * Stores `Min` and `Max` vector lanes in archive order.
   */
  template <>
  void AxisAlignedBox3<float>::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    archive->WriteFloat(Min.x);
    archive->WriteFloat(Min.y);
    archive->WriteFloat(Min.z);
    archive->WriteFloat(Max.x);
    archive->WriteFloat(Max.y);
    archive->WriteFloat(Max.z);
  }
} // namespace moho::math

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::AxisAlignedBox3f>`.
   */
  struct AxisAlignedBox3fSerializer : scfa::SerSaveLoadHelper<moho::math::AxisAlignedBox3f>
  {};
} // namespace moho

namespace
{
  moho::AxisAlignedBox3fSerializer gAxisAlignedBox3fSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Vector2i>`.
   */
  struct Vector2iSerializer : scfa::SerSaveLoadHelper<moho::math::Vector2i>
  {};
} // namespace moho

namespace
{
  moho::Vector2iSerializer gVector2iSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Vector3i>`.
   */
  struct Vector3iSerializer : scfa::SerSaveLoadHelper<moho::math::Vector3i>
  {};
} // namespace moho

namespace
{
  moho::Vector3iSerializer gVector3iSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Vector2f>`.
   */
  struct Vector2fSerializer : scfa::SerSaveLoadHelper<moho::math::Vector2f>
  {};
} // namespace moho

namespace
{
  moho::Vector2fSerializer gVector2fSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Vector3f>`.
   */
  struct Vector3fSerializer : scfa::SerSaveLoadHelper<moho::math::Vector3f>
  {};
} // namespace moho

namespace
{
  moho::Vector3fSerializer gVector3fSerializer;
} // namespace

namespace moho
{
  struct Vector4fSerializer : scfa::SerSaveLoadHelper<Vector4f>
  {};
} // namespace moho

namespace
{
  moho::Vector4fSerializer gVector4fSerializer;
} // namespace

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<moho::math::Quaternionf>`.
   */
  struct QuaternionfSerializer : scfa::SerSaveLoadHelper<moho::math::Quaternionf>
  {};
} // namespace moho

namespace
{
  moho::QuaternionfSerializer gQuaternionfSerializer;
} // namespace

namespace moho
{
  struct VEulers3Serializer : scfa::SerSaveLoadHelper<VEulers3>
  {};
} // namespace moho

namespace
{
  moho::VEulers3Serializer gVEulers3Serializer;
} // namespace
