// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#262): the software x87's routines without a transcendental instruction, on the model of
// the x87 unit at _PC_24: the reference, and what a call falls back to.
#pragma once

#include "legacy/math/x87/common/EngineNaN.h"
#include "legacy/math/x87/intel/Arithmetic.h"
#include "legacy/math/x87/intel/Convert.h"

#include <cstdint>

#pragma clang fp contract(off)

namespace fa::x87::exact
{
  using namespace detail;

  // ---- The processor's operations at _PC_24 ----

  [[nodiscard]] inline Ext Add24(
    const Ext& a,
    const Ext& b
  ) noexcept
  {
    return Add(a, b, P24);
  }
  [[nodiscard]] inline Ext Sub24(
    const Ext& a,
    const Ext& b
  ) noexcept
  {
    return Sub(a, b, P24);
  }
  [[nodiscard]] inline Ext Mul24(
    const Ext& a,
    const Ext& b
  ) noexcept
  {
    return Mul(a, b, P24);
  }
  [[nodiscard]] inline Ext Div24(
    const Ext& a,
    const Ext& b
  ) noexcept
  {
    return Div(a, b, P24);
  }
  [[nodiscard]] inline Ext Sqrt24(
    const Ext& a
  ) noexcept
  {
    return Sqrt(a, P24);
  }

  // ---- The routines ----

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Multiply(
    const float a,
    const float b
  ) noexcept
  {
    return StoreFloat(Mul24(Load(a), Operand(b)));
  }

  [[nodiscard]] inline Ext BilinearBody(
    const float h00,
    const float h01,
    const float h10,
    const float h11,
    const float fx,
    const float fz
  ) noexcept
  {
    const Ext nearRow = Add24(Load(h00), Mul24(Sub24(Load(h01), Load(h00)), Load(fz))); // h00 + (h01-h00)fz
    const Ext farRow = Add24(Load(h10), Mul24(Load(fz), Sub24(Load(h11), Load(h10))));  // h10 + fz(h11-h10)
    return Add24(nearRow, Mul24(Sub24(farRow, nearRow), Operand(fx)));                  // a + (b-a)fx
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float BilinearHeight(
    const float h00,
    const float h01,
    const float h10,
    const float h11,
    const float fx,
    const float fz
  ) noexcept
  {
    const auto result = BilinearBody(h00, h01, h10, h11, fx, fz);
    return StoreFloat(result);
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float SubtractBilinearHeight(
    const float top,
    const float h00,
    const float h01,
    const float h10,
    const float h11,
    const float fx,
    const float fz
  ) noexcept
  {
    const auto height = BilinearBody(h00, h01, h10, h11, fx, fz);
    const auto result = Sub24(Operand(top), height); // fsubr m32
    return StoreFloat(result);
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float TwisterWordInRange(
    const float lower,
    const float upper,
    const std::uint32_t word
  ) noexcept
  {
    Ext w = LoadInteger(static_cast<std::int32_t>(word)); // fild: exact
    if (static_cast<std::int32_t>(word) < 0) {
      w = Add24(w, Load(0x1p32f)); // fadd 2^32
    }
    const Ext range = Sub24(Load(upper), Load(lower));
    const Ext scaled = Mul24(Mul24(range, w), Load(0x1p-32f));
    const Ext result = Add24(Load(lower), scaled);
    return StoreFloat(result);
  }

  template <bool kOfEngine = false>
  [[gnu::cold, gnu::noinline]] inline void ScaleVectorMaxLength(
    float* const x,
    float* const y,
    float* const z,
    const float maxLength,
    const float lengthSq
  ) noexcept
  {
    const Ext scale =
      Div24(Operand(ToUnit<kOfEngine>(maxLength)), Sqrt24(Load(ToUnit<kOfEngine>(lengthSq)))); // fsqrt; fdivr m32
    *x = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(*x)), scale)));
    *y = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(*y)), scale)));
    *z = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(*z))))); // fmul m32
  }

  template <bool kOfEngine = false>
  [[gnu::cold, gnu::noinline]] inline void ScaleVectorToLength(
    float* const dest,
    const float* const source,
    const float lengthSq,
    const float length
  ) noexcept
  {
    const Ext scale = Div24(Operand(ToUnit<kOfEngine>(length)), Sqrt24(Load(ToUnit<kOfEngine>(lengthSq))));
    dest[0] = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(source[0])), scale)));
    dest[1] = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(source[1]))))); // fmul m32
    dest[2] = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(source[2])))));
  }

  template <bool kOfEngine = false>
  [[gnu::cold, gnu::noinline]] inline void ScaleVector(
    float* const dest,
    const float* const source,
    const float scaleValue
  ) noexcept
  {
    const Ext scale = Load(ToUnit<kOfEngine>(scaleValue));
    dest[0] = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(source[0])), scale)));
    dest[1] = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(source[1])), scale)));
    dest[2] = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(source[2]))))); // fmul m32
  }

  template <bool kOfEngine = false>
  [[gnu::cold, gnu::noinline]] inline void ScaleVectorToLengthOf(
    float* const dest,
    const float* const source,
    const float* const target,
    const float sourceLengthSq
  ) noexcept
  {
    const Ext t0 = Load(ToUnit<kOfEngine>(target[0]));
    const Ext t1 = Load(ToUnit<kOfEngine>(target[1]));
    const Ext t2 = Load(ToUnit<kOfEngine>(target[2]));
    const Ext sum = Add24(Add24(Mul24(t0, t0), Mul24(t1, t1)), Mul24(t2, t2));
    const Ext scale = Sqrt24(Div24(sum, Operand(ToUnit<kOfEngine>(sourceLengthSq))));
    dest[0] = FromUnit<kOfEngine>(StoreFloat(Mul24(Load(ToUnit<kOfEngine>(source[0])), scale)));
    dest[1] = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(source[1]))))); // fmul m32
    dest[2] = FromUnit<kOfEngine>(StoreFloat(Mul24(scale, Operand(ToUnit<kOfEngine>(source[2])))));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float BoxRadiusOnAxis(
    const float* const box,
    const float* const axis
  ) noexcept
  {
    // box: center 0x00, axis0 0x0C, axis1 0x18, axis2 0x24, extents 0x30 (float lanes 0..14).
    const Ext a0 = Load(axis[0]);
    const Ext a1 = Load(axis[1]);
    const Ext a2 = Load(axis[2]);
    // Third axis: (B28*a1 + B2C*a2) + B24*a0, |.| * extent2.
    const Ext p1 = Mul24(Load(box[10]), a1);
    const Ext p2 = Mul24(Load(box[11]), a2);
    const Ext d2 = Add24(Add24(p2, p1), Mul24(Load(box[9]), a0));
    const Ext r2 = Mul24(Abs(d2), Operand(box[14]));
    // Second axis: (B1C*a1 + B20*a2) + B18*a0, |.| * extent1.
    const Ext q12 = Add24(Mul24(Load(box[7]), a1), Mul24(Load(box[8]), a2));
    const Ext d1 = Add24(q12, Mul24(Load(box[6]), a0));
    const Ext r1 = Mul24(Abs(d1), Operand(box[13]));
    const Ext acc = Add24(r2, r1);
    // First axis: (a2*B14 + a1*B10) + a0*B0C, |.| * extent0.
    const Ext u12 = Add24(Mul24(a2, Load(box[5])), Mul24(a1, Load(box[4])));
    const Ext d0 = Add24(u12, Mul24(a0, Operand(box[3])));
    const Ext r0 = Mul24(Abs(d0), Operand(box[12]));
    const Ext result = Add24(acc, r0);
    return StoreFloat(result);
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float VectorLengthZYX(
    const float* const lanes
  ) noexcept
  {
    const Ext z = Load(lanes[2]);
    const Ext y = Load(lanes[1]);
    const Ext x = Load(lanes[0]);
    const Ext result = Sqrt24(Add24(Add24(Mul24(z, z), Mul24(y, y)), Mul24(x, x)));
    return StoreFloat(result);
  }
} // namespace fa::x87::exact
