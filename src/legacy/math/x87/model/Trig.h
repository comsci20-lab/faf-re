// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#262): the routines of legacy/math/X87Math64.S with a sine, cosine or tangent, on the model of
// the x87 unit, instruction by instruction with the register stack kept in named values.
// They define the results; the fast paths call them for what they leave undecided, so they are cold and out of line.
#pragma once

#include "legacy/math/x87/common/EngineNaN.h"
#include "legacy/math/x87/intel/Arithmetic.h"
#include "legacy/math/x87/intel/Convert.h"
#include "legacy/math/x87/intel/Trig.h"

#pragma clang fp contract(off)

namespace fa::x87::exact
{
  using namespace detail;

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Sinf(
    const float x
  ) noexcept
  {
    return StoreFloat(Fsin(Load(x)));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Cosf(
    const float x
  ) noexcept
  {
    return StoreFloat(Fcos(Load(x)));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Tanf(
    const float x
  ) noexcept
  {
    Ext tangent;
    if (!Fptan(Load(x), tangent)) {
      // Out of range: nothing pushed, so `fstp st(0)` pops x and the `fstp m32` stores from an
      // empty register - the stack underflow's masked response, the indefinite.
      return StoreFloat(Indefinite());
    }
    return StoreFloat(tangent);
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float SinTimesCos(
    const float sinArg,
    const float cosArg
  ) noexcept
  {
    const Ext c = Fcos(Load(cosArg));
    const Ext s = Fsin(Load(sinArg));
    return StoreFloat(Mul(c, s, P24));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float SinOfProductTimes(
    const float a,
    const float b,
    const float factor
  ) noexcept
  {
    const Ext product = Mul(Load(a), Operand(b), P24);           // fmul m32
    return StoreFloat(Mul(Fsin(product), Operand(factor), P24)); // fmul m32
  }

  template <bool kOfEngine = false>
  [[gnu::cold, gnu::noinline]] inline void SlerpSphericalBlend(
    float* const outLanes,
    const float* const q1Lanes,
    const float* const rhsLanes,
    const float angle,
    const float oneMinusT,
    const float t
  ) noexcept
  {
    const Ext a = Load(ToUnit<kOfEngine>(angle));
    const Ext inverseSine = Div(kFld1, Fsin(a), P24);                                               // fld1; fdivrp
    const Ext w1 = Mul(Fsin(Mul(a, Operand(ToUnit<kOfEngine>(oneMinusT)), P24)), inverseSine, P24); // sin(A(1-t)) * inv
    const Ext w2 = Mul(inverseSine, Fsin(Mul(a, Load(ToUnit<kOfEngine>(t)), P24)), P24);            // inv * sin(At)
    for (int lane = 0; lane < 3; ++lane) {
      const Ext q = Mul(Load(ToUnit<kOfEngine>(q1Lanes[lane])), w1, P24);
      const Ext r = Mul(Load(ToUnit<kOfEngine>(rhsLanes[lane])), w2, P24);
      outLanes[lane] = FromUnit<kOfEngine>(StoreFloat(Add(q, r, P24)));
    }
    const Ext q = Mul(w1, Load(ToUnit<kOfEngine>(q1Lanes[3])), P24);     // fmulp st2, st0
    const Ext r = Mul(w2, Operand(ToUnit<kOfEngine>(rhsLanes[3])), P24); // fmul m32
    outLanes[3] = FromUnit<kOfEngine>(StoreFloat(Add(q, r, P24)));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float CosTimesCos(
    const float firstArg,
    const float secondArg
  ) noexcept
  {
    const Ext second = Fcos(Load(secondArg));
    const Ext first = Fcos(Load(firstArg));
    return StoreFloat(Mul(second, first, P24));
  }
} // namespace fa::x87::exact
