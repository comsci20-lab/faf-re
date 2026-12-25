// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#262): the routines of legacy/math/X87Math64.S with an arctangent, on the model of
// the x87 unit, instruction by instruction with the register stack kept in named values.
// They define the results; the fast paths call them for what they leave undecided, so they are cold and out of line.
#pragma once

#include "legacy/math/x87/intel/Arithmetic.h"
#include "legacy/math/x87/intel/Atan.h"
#include "legacy/math/x87/intel/Convert.h"

#pragma clang fp contract(off)

namespace fa::x87::exact
{
  using namespace detail;

  [[nodiscard]] inline Ext AcosAsinRadicand(
    const Ext& x
  ) noexcept
  {
    // fld1; fadd st0, st1 -> 1 + x;  fld1; fsub st0, st2 -> 1 - x;  fmulp;  fsqrt
    const Ext onePlus = Add(kFld1, x, P24);
    const Ext oneMinus = Sub(kFld1, x, P24);
    return Sqrt(Mul(onePlus, oneMinus, P24), P24);
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Atan2f(
    const float y,
    const float x
  ) noexcept
  {
    return StoreFloat(Fpatan(Load(y), Load(x)));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline double Acos(
    const double x
  ) noexcept
  {
    const Ext value = Load(x);
    return StoreDouble(Fpatan(AcosAsinRadicand(value), value)); // fxch: atan(s / x)
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline double Asin(
    const double x
  ) noexcept
  {
    const Ext value = Load(x);
    return StoreDouble(Fpatan(value, AcosAsinRadicand(value))); // atan(x / s)
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Acosf(
    const float x
  ) noexcept
  {
    return static_cast<float>(Acos(x));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Asinf(
    const float x
  ) noexcept
  {
    return static_cast<float>(Asin(x));
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Atan2Difference(
    const float firstY,
    const float firstX,
    const float secondY,
    const float secondX
  ) noexcept
  {
    const float first = StoreFloat(Fpatan(Load(firstY), Load(firstX))); // fstp m32
    const Ext second = Fpatan(Load(secondY), Load(secondX));
    return StoreFloat(Sub(Operand(first), second, P24)); // fsubr m32: first - second
  }

  [[nodiscard, gnu::cold, gnu::noinline]] inline float Atan2Plus(
    const float y,
    const float x,
    const float addend
  ) noexcept
  {
    return StoreFloat(Add(Fpatan(Load(y), Load(x)), Operand(addend), P24)); // fadd m32
  }
} // namespace fa::x87::exact
