// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#262): `fa::x87::testing` of legacy/math/X87Soft.h, for the tests and tools: the routines on
// the model of the x87 unit alone, and the model's instructions on their own.
#include "legacy/math/X87Soft.h"

#include "legacy/math/x87/intel/Atan.h"
#include "legacy/math/x87/intel/Convert.h"
#include "legacy/math/x87/intel/Exp.h"
#include "legacy/math/x87/intel/Log.h"
#include "legacy/math/x87/intel/Trig.h"
#include "legacy/math/x87/model/Angles.h"
#include "legacy/math/x87/model/Arithmetic.h"
#include "legacy/math/x87/model/LogExp.h"
#include "legacy/math/x87/model/Trig.h"

#include <algorithm>

namespace fa::x87
{
  using namespace detail;

  namespace testing
  {
    float SinfExact(
      const float x
    ) noexcept
    {
      return exact::Sinf(x);
    }

    float CosfExact(
      const float x
    ) noexcept
    {
      return exact::Cosf(x);
    }

    float TanfExact(
      const float x
    ) noexcept
    {
      return exact::Tanf(x);
    }

    float Atan2fExact(
      const float y,
      const float x
    ) noexcept
    {
      return exact::Atan2f(y, x);
    }

    double AcosExact(
      const double x
    ) noexcept
    {
      return exact::Acos(x);
    }

    double AsinExact(
      const double x
    ) noexcept
    {
      return exact::Asin(x);
    }

    float AcosfExact(
      const float x
    ) noexcept
    {
      return exact::Acosf(x);
    }

    float AsinfExact(
      const float x
    ) noexcept
    {
      return exact::Asinf(x);
    }

    double PowExact(
      const double x,
      const double y
    ) noexcept
    {
      return exact::Pow(x, y);
    }

    float Atan2DifferenceExact(
      const float firstY,
      const float firstX,
      const float secondY,
      const float secondX
    ) noexcept
    {
      return exact::Atan2Difference(firstY, firstX, secondY, secondX);
    }

    float Atan2PlusExact(
      const float y,
      const float x,
      const float addend
    ) noexcept
    {
      return exact::Atan2Plus(y, x, addend);
    }

    float SinTimesCosExact(
      const float sinArg,
      const float cosArg
    ) noexcept
    {
      return exact::SinTimesCos(sinArg, cosArg);
    }

    float SinOfProductTimesExact(
      const float a,
      const float b,
      const float factor
    ) noexcept
    {
      return exact::SinOfProductTimes(a, b, factor);
    }

    void SlerpSphericalBlendExact(
      float* const outLanes,
      const float* const q1Lanes,
      const float* const rhsLanes,
      const float angle,
      const float oneMinusT,
      const float t
    ) noexcept
    {
      exact::SlerpSphericalBlend(outLanes, q1Lanes, rhsLanes, angle, oneMinusT, t);
    }

    float IntrinsicExpExact(
      const float x
    ) noexcept
    {
      return exact::IntrinsicExp(x);
    }

    float IntrinsicLnExact(
      const float x
    ) noexcept
    {
      return exact::IntrinsicLn(x);
    }

    float IntrinsicLog10Exact(
      const float x
    ) noexcept
    {
      return exact::IntrinsicLog10(x);
    }

    float IntrinsicLnQuotientExact(
      const float x,
      const double base
    ) noexcept
    {
      return exact::IntrinsicLnQuotient(x, base);
    }

    float ScaledLnQuotientExact(
      const float numerator,
      const float denominator,
      const float scale
    ) noexcept
    {
      return exact::ScaledLnQuotient(numerator, denominator, scale);
    }

    float CosTimesCosExact(
      const float firstArg,
      const float secondArg
    ) noexcept
    {
      return exact::CosTimesCos(firstArg, secondArg);
    }

    float BilinearHeightExact(
      const float h00,
      const float h01,
      const float h10,
      const float h11,
      const float fracX,
      const float fracZ
    ) noexcept
    {
      return exact::BilinearHeight(h00, h01, h10, h11, fracX, fracZ);
    }

    float SubtractBilinearHeightExact(
      const float top,
      const float h00,
      const float h01,
      const float h10,
      const float h11,
      const float fracX,
      const float fracZ
    ) noexcept
    {
      return exact::SubtractBilinearHeight(top, h00, h01, h10, h11, fracX, fracZ);
    }

    void ScaleVectorMaxLengthExact(
      float* const x,
      float* const y,
      float* const z,
      const float maxLength,
      const float lengthSq
    ) noexcept
    {
      exact::ScaleVectorMaxLength(x, y, z, maxLength, lengthSq);
    }

    void ScaleVectorToLengthExact(
      float* const destLanes,
      const float* const sourceLanes,
      const float lengthSq,
      const float length
    ) noexcept
    {
      exact::ScaleVectorToLength(destLanes, sourceLanes, lengthSq, length);
    }

    void ScaleVectorExact(
      float* const destLanes,
      const float* const sourceLanes,
      const float scale
    ) noexcept
    {
      exact::ScaleVector(destLanes, sourceLanes, scale);
    }

    float BoxRadiusOnAxisExact(
      const float* const boxLanes,
      const float* const axisLanes
    ) noexcept
    {
      return exact::BoxRadiusOnAxis(boxLanes, axisLanes);
    }

    float VectorLengthZYXExact(
      const float* const lanes
    ) noexcept
    {
      return exact::VectorLengthZYX(lanes);
    }

    void ScaleVectorToLengthOfExact(
      float* const destLanes,
      const float* const sourceLanes,
      const float* const targetLanes,
      const float sourceLengthSq
    ) noexcept
    {
      exact::ScaleVectorToLengthOf(destLanes, sourceLanes, targetLanes, sourceLengthSq);
    }

    float TwisterWordInRangeExact(
      const float lower,
      const float upper,
      const std::uint32_t word
    ) noexcept
    {
      return exact::TwisterWordInRange(lower, upper, word);
    }

    namespace
    {
      [[nodiscard]] Ext FromExtended(
        const Extended v
      ) noexcept
      {
        const bool negative = (v.signExponent & 0x8000) != 0;
        if ((v.signExponent & 0x7FFF) == 0x7FFF) {
          return v.significand == kIntegerBit ? Infinity(negative)
                                              : Ext{v.significand, kMaxExp + 1, negative, Class::NaN};
        }
        return v.significand == 0 ? Zero(negative)
                                  : Finite(negative, std::max(v.signExponent & 0x7FFF, 1) - 16383, v.significand);
      }

      [[nodiscard]] Extended ToExtended(
        const Ext& a
      ) noexcept
      {
        const u64 significand = a.cls == Class::Zero ? 0 : a.cls == Class::Infinity ? kIntegerBit : a.sig;
        const bool normal = (significand & kIntegerBit) != 0; // a denormal's exponent field is 0
        const int exponent = a.cls == Class::Finite ? (normal ? a.exp + 16383 : 0) : a.cls == Class::Zero ? 0 : 0x7FFF;
        return {significand, static_cast<std::uint16_t>((a.negative ? 0x8000 : 0) | exponent)};
      }

      [[nodiscard]] Internal ToInternal(
        const microcode::Reg& a
      ) noexcept
      {
        return {static_cast<u64>(a.m >> 3), static_cast<std::uint8_t>(static_cast<unsigned>(a.m) & 7), a.e, a.neg};
      }
    } // namespace

    Extended AcosAsinRadicand(
      const double x
    ) noexcept
    {
      return ToExtended(exact::AcosAsinRadicand(Load(x)));
    }

    Extended Fld(
      const double x
    ) noexcept
    {
      return ToExtended(Load(x));
    }

    Internal Log2(
      const Extended x
    ) noexcept
    {
      return ToInternal(microcode::Log2(microcode::Load(FromExtended(x))));
    }

    Reduced ReduceAngle(
      const Extended x
    ) noexcept
    {
      const microcode::Angle angle = microcode::ReduceAngle(FromExtended(x));
      return {ToInternal(angle.r), angle.quadrant};
    }

    Extended Fsin(
      const Extended x
    ) noexcept
    {
      return ToExtended(detail::Fsin(FromExtended(x)));
    }

    Extended Fcos(
      const Extended x
    ) noexcept
    {
      return ToExtended(detail::Fcos(FromExtended(x)));
    }

    Extended Fptan(
      const Extended x
    ) noexcept
    {
      Ext tangent;
      return ToExtended(detail::Fptan(FromExtended(x), tangent) ? tangent : Indefinite());
    }

    Extended F2xm1(
      const Extended x
    ) noexcept
    {
      return ToExtended(detail::F2xm1(FromExtended(x)));
    }

    Extended Fyl2x(
      const Extended y,
      const Extended x
    ) noexcept
    {
      return ToExtended(detail::Fyl2x(FromExtended(y), FromExtended(x)));
    }

    Extended Fpatan(
      const Extended y,
      const Extended x
    ) noexcept
    {
      return ToExtended(detail::Fpatan(FromExtended(y), FromExtended(x)));
    }
  } // namespace testing
} // namespace fa::x87
