// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/math/Vector3.h"
#include "moho/math/Quaternion.h"

namespace moho
{
  using Vector3f = moho::math::Vector3f;

  template <class T>
  [[nodiscard]] const T& Zeroed();

  template <class T>
  [[nodiscard]] const T& Invalid();

  /**
   * Scales a 3D vector in place so its length matches the requested target
   * length.
   */
  [[nodiscard]] bool VecSetLength(moho::math::Vector3f* vector, float targetLength);

  /**
   * Clamps a 3D vector in place to at most `maxLength`, preserving direction. Vectors already within the limit are left
   * untouched. Returns whether the vector was scaled.
   */
  [[nodiscard]] bool VecLimitLengthTo(moho::math::Vector3f* vector, float maxLength) noexcept;

  /**
   * Scales one vector in place by `1/divisor`; when `divisor == 0`, writes
   * `FLT_MAX` into all three lanes.
   */
  [[nodiscard]] moho::math::Vector3f*
  VecScaleByReciprocalOrSetMax(moho::math::Vector3f* vector, float divisor) noexcept;

  /**
   * Writes `sourceVector` scaled to the magnitude of `targetLengthVector` into `destination`; if `sourceVector` is
   * zero-length, copies `targetLengthVector` directly.
   */
  [[nodiscard]] moho::math::Vector3f* VecSetLengthTo(
    moho::math::Vector3f* destination,
    const moho::math::Vector3f* targetLengthVector,
    const moho::math::Vector3f* sourceVector
  ) noexcept;

  /**
   * Reflects `incident` about `normal` (`incident - 2*dot(incident,normal)*normal`)
   * and writes the result into `destination`.
   */
  [[nodiscard]] moho::math::Vector3f* ReflectVector3fAcrossNormal(
    moho::math::Vector3f* destination,
    const moho::math::Vector3f* incident,
    const moho::math::Vector3f* normal
  ) noexcept;

  /**
   * Writes `source / |source|` into `dest`, or zero when the length is not
   * positive; the reciprocal is formed once and multiplied into each lane.
   */
  moho::math::Vector3f* NormalizeVectorInto(moho::math::Vector3f* dest, const moho::math::Vector3f& source) noexcept;

  /**
   * Returns true when all three lanes of the input vector are non-NaN. Shared
   * validator with 54+ callsites across unit motion, tasks, and command lanes.
   */
  [[nodiscard]] bool IsValidVector3f(const moho::math::Vector3f& value) noexcept;

  /**
   * Returns true when the vector squared-length is within `0.001f` of unit
   * length.
   */
  [[nodiscard]] bool IsUnitLengthVector3f(const moho::math::Vector3f& value) noexcept;

  /**
   * Returns squared Euclidean 3D distance between two Vector3f points.
   */
  [[nodiscard]] float DistanceSquared3D(const moho::math::Vector3f& from, const moho::math::Vector3f& to) noexcept;

  /**
   * Returns index of the axis with the largest absolute component
   * (`0=x`, `1=y`, `2=z`).
   */
  [[nodiscard]] int VEC_LargestAxis(const moho::math::Vector3f& value) noexcept;

  /**
   * Returns the planar heading angle in radians from one vector lane using
   * `atan2(x, z)`.
   */
  [[nodiscard]] float VEC_HeadingFromXZ(const moho::math::Vector3f* value) noexcept;

  /**
   * Builds one quaternion from axis + roll radians (`axis * sin(roll/2)`,
   * `w = cos(roll/2)`).
   */
  moho::math::Quaternionf*
  EulerRollToQuat(const moho::math::Vector3f* axis, moho::math::Quaternionf* outQuaternion, float roll);

  /**
   * Returns process-lifetime singleton zero Vector3f (`x=y=z=0.0f`).
   */
  template <>
  [[nodiscard]] const moho::math::Vector3f& Zeroed<moho::math::Vector3f>();

  /**
   * Returns process-lifetime singleton invalid Vector3f (all lanes set to NaN).
   */
  template <>
  [[nodiscard]] const moho::math::Vector3f& Invalid<moho::math::Vector3f>();

  /**
   * Returns process-lifetime singleton zero Quaternionf
   * (`x=y=z=w=0.0f`).
   */
  template <>
  [[nodiscard]] const moho::math::Quaternionf& Zeroed<moho::math::Quaternionf>();

  static_assert(sizeof(Vector3f) == 0x0C, "moho::Vector3f size must be 0x0C");
} // namespace moho
