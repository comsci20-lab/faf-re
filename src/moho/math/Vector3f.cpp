// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Vector3f.h"
#include "legacy/math/X87Math.h"

#include <cmath>
#include <limits>

#include "scfa/core/utils/Global.h"
#include "platform/NanSign.h"

namespace moho
{
  /**
   * Checks each Vector3f lane for NaN. Binary uses a chain of `isnan(x/y/z)` calls; mirrored here as `!std::isnan(...)`
   * to preserve the exact "reject NaN, accept infinities" semantic of the original.
   */
  [[nodiscard]] bool IsValidVector3f(
    const moho::math::Vector3f& value
  ) noexcept
  {
    return !std::isnan(value.x) && !std::isnan(value.y) && !std::isnan(value.z);
  }

  /**
   * Writes `source / |source|` into `dest`, or zero when the length is not
   * positive; the reciprocal is formed once and multiplied into each lane.
   */
  moho::math::Vector3f* NormalizeVectorInto(
    moho::math::Vector3f* const dest,
    const moho::math::Vector3f& source
  ) noexcept
  {
    const float length = std::sqrt((source.x * source.x) + (source.y * source.y) + (source.z * source.z));
    if (length > 0.0f) {
      const float inverse = 1.0f / length;
      dest->x = source.x * inverse;
      dest->y = inverse * source.y;
      dest->z = inverse * source.z;
    } else {
      *dest = moho::math::Vector3f::Zero();
    }
    return dest;
  }

  /**
   * Clamps a 3D vector in place to at most `maxLength`, preserving direction. The scale `maxLength / sqrt(lengthSq)`
   * and the three component multiplies all run in x87 extended precision with a single float store per component.
   */
  [[nodiscard]] bool VecLimitLengthTo(
    moho::math::Vector3f* const vector,
    const float maxLength
  ) noexcept
  {
    if (vector == nullptr) {
      return false;
    }

    const float lengthSq = (vector->x * vector->x) + (vector->y * vector->y) + (vector->z * vector->z);
    if ((maxLength * maxLength) >= lengthSq) {
      return false;
    }

    fa::ScaleVectorByMaxLengthX87(vector->x, vector->y, vector->z, maxLength);
    return true;
  }

  /**
   * Returns true when the vector squared-length is within `0.001f` of unit
   * length.
   */
  bool IsUnitLengthVector3f(
    const moho::math::Vector3f& value
  ) noexcept
  {
    const float squaredLength = (value.x * value.x) + (value.y * value.y) + (value.z * value.z);
    return platform::Abs(squaredLength - 1.0f) <= 0.001f;
  }

  /**
   * Returns squared Euclidean 3D distance between two Vector3f points.
   */
  float DistanceSquared3D(
    const moho::math::Vector3f& from,
    const moho::math::Vector3f& to
  ) noexcept
  {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float dz = to.z - from.z;
    return ((dx * dx) + (dz * dz)) + (dy * dy);
  }

  /**
   * Returns the axis index (`0=x`, `1=y`, `2=z`) of the component
   * with greatest absolute magnitude.
   */
  int VEC_LargestAxis(
    const moho::math::Vector3f& value
  ) noexcept
  {
    const bool yDominatesX = platform::Abs(value.y) > platform::Abs(value.x);
    const int dominantAxis = yDominatesX ? 1 : 0;
    const float* const lanes = &value.x;
    if (platform::Abs(value.z) > platform::Abs(lanes[dominantAxis])) {
      return 2;
    }

    return dominantAxis;
  }

  /**
   * Returns the planar heading angle in radians for one vector using
   * `atan2(x, z)`.
   */
  float VEC_HeadingFromXZ(
    const moho::math::Vector3f* const value
  ) noexcept
  {
    return fa::atan2(value->x, value->z);
  }

  /**
   * Normalizes the input vector and then rescales it to the requested target length. Returns false when the source
   * vector has no positive squared length.
   */
  [[nodiscard]] bool VecSetLength(
    moho::math::Vector3f* const vector,
    const float targetLength
  )
  {
    const float x = vector->x;
    const float lengthSq = (x * x) + (vector->y * vector->y) + (vector->z * vector->z);
    if (!(lengthSq > 0.0f)) {
      return false;
    }

    // `targetLength / sqrt(lengthSq)` stays on the x87 stack (extended exponent) across the three multiplies; a float
    // scale overflowed / went denormal for far-apart magnitudes (difffuzz).
    fa::ScaleVectorToLengthX87(&vector->x, &vector->x, lengthSq, targetLength);
    return true;
  }

  /**
   * Scales one vector in place by `1/divisor`; when `divisor == 0`, writes
   * `FLT_MAX` into all lanes.
   */
  moho::math::Vector3f* VecScaleByReciprocalOrSetMax(
    moho::math::Vector3f* const vector,
    const float divisor
  ) noexcept
  {
    if (divisor == 0.0f) {
      constexpr float kMaxFloat = std::numeric_limits<float>::max();
      vector->x = kMaxFloat;
      vector->y = kMaxFloat;
      vector->z = kMaxFloat;
      return vector;
    }

    const float reciprocal = 1.0f / divisor;
    vector->x *= reciprocal;
    vector->y *= reciprocal;
    vector->z *= reciprocal;
    return vector;
  }

  /**
   * Scales `sourceVector` to match the length of `targetLengthVector` and stores the result in `destination`; falls
   * back to copying `targetLengthVector` when `sourceVector` has zero squared length.
   */
  moho::math::Vector3f* VecSetLengthTo(
    moho::math::Vector3f* const destination,
    const moho::math::Vector3f* const targetLengthVector,
    const moho::math::Vector3f* const sourceVector
  ) noexcept
  {
    const float sourceX = sourceVector->x;
    const float sourceLengthSq =
      (sourceX * sourceX) + (sourceVector->y * sourceVector->y) + (sourceVector->z * sourceVector->z);
    if (!(sourceLengthSq > 0.0f)) {
      *destination = *targetLengthVector;
      return destination;
    }

    // |target|^2, the division by the float source length and the fsqrt all
    // stay on the x87 stack (extended exponent). In float the ratio overflowed
    // for a short source and returned infinities where the engine returns a
    // vector of the target's length (difffuzz).
    fa::ScaleVectorToLengthOfX87(&destination->x, &sourceVector->x, &targetLengthVector->x, sourceLengthSq);
    return destination;
  }

  /**
   * Reflects one incident vector about one surface-normal vector and writes
   * the resulting vector lanes to `destination`.
   */
  moho::math::Vector3f* ReflectVector3fAcrossNormal(
    moho::math::Vector3f* const destination,
    const moho::math::Vector3f* const incident,
    const moho::math::Vector3f* const normal
  ) noexcept
  {
    const float projectionScale =
      ((incident->x * normal->x) + (incident->y * normal->y) + (incident->z * normal->z)) * 2.0f;
    destination->x = incident->x - (normal->x * projectionScale);
    destination->y = incident->y - (normal->y * projectionScale);
    destination->z = incident->z - (normal->z * projectionScale);
    return destination;
  }

  /**
   * Lazily initializes one process-static quaternion lane with all components
   * set to `0.0f`, then returns it by reference.
   */
  template <>
  const moho::math::Quaternionf& Zeroed<moho::math::Quaternionf>()
  {
    static moho::math::Quaternionf zeroQuaternion{};
    static bool initialized = false;
    if (!initialized) {
      zeroQuaternion.x = 0.0f;
      zeroQuaternion.y = 0.0f;
      zeroQuaternion.z = 0.0f;
      zeroQuaternion.w = 0.0f;
      initialized = true;
    }

    return zeroQuaternion;
  }

  /**
   * Returns one process-static zero vector singleton.
   */
  template <>
  const moho::math::Vector3f& Zeroed<moho::math::Vector3f>()
  {
    static moho::math::Vector3f zeroVector{0.0f, 0.0f, 0.0f};
    return zeroVector;
  }

  /**
   * Lazily initializes one process-static invalid vector with NaN lanes and
   * returns it by reference.
   */
  template <>
  const moho::math::Vector3f& Invalid<moho::math::Vector3f>()
  {
    static moho::math::Vector3f invalidVector{};
    static bool initialized = false;
    if (!initialized) {
      const float nanValue = scfa::NaN;
      invalidVector.x = nanValue;
      invalidVector.y = nanValue;
      invalidVector.z = nanValue;
      initialized = true;
    }

    return invalidVector;
  }

  /**
   * Converts one axis+roll pair into quaternion lanes.
   */
  moho::math::Quaternionf* EulerRollToQuat(
    const moho::math::Vector3f* const axis,
    moho::math::Quaternionf* const outQuaternion,
    const float roll
  )
  {
    const float halfRoll = roll * 0.5f;
    const auto [sinHalfRoll, cosHalfRoll] = fa::SinCosX87(halfRoll);
    outQuaternion->w = cosHalfRoll;
    // `axis * sin` multiplies on the x87 stack, one float store per lane
    // (differs from SSE only for a denormal product).
    fa::ScaleVectorX87(&outQuaternion->x, &axis->x, sinHalfRoll);
    return outQuaternion;
  }
} // namespace moho
