// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cmath>
#include <cstdint>
#include <type_traits>

/**
 * The CRT's SSE2 math lane (`_set_SSE2_enable`): CScApp turns it off unless
 * /sse2 is given, so the `_CI*` entries fa::acos, asin and pow reproduce take
 * their x87 bodies. Defined in X87Math.cpp next to the helpers that read it.
 */
extern "C" int global_mode_sse2;
extern "C" int __cdecl SetSse2Mode(int enableSse2);

namespace fa
{
  /**
   * Added in our engine implementation (sim_SseIntRounding, x86/x64): `RoundToInt`, `FloorToIntX87` and
   * `CeilToIntX87` convert with SSE's `cvtss2si` (round to nearest even under the sim's MXCSR, the integer
   * indefinite 0x80000000 for NaN and out of range, as `fistp` gives) instead of an x87 routine and a libm
   * `nearbyint` call. Same value for every float.
   */
  extern bool gSseIntRounding;

  [[nodiscard]] std::int32_t RoundToInt(float value) noexcept;
  /**
   * Outside the int range the `fistp` stores the integer indefinite 0x80000000, and a NaN floors to 0x7FFFFFFF.
   * `static_cast<int>(floor(x))` is undefined there.
   */
  [[nodiscard]] std::int32_t FloorToIntX87(float value) noexcept;
  [[nodiscard]] std::int32_t CeilToIntX87(float value) noexcept;
  /**
   * The MSVC8 CRT's `__ftol2_sse`: truncation toward zero, and the integer indefinite 0x80000000 for
   * NaN or a value outside the int32 range.
   */
  [[nodiscard]] inline std::int32_t TruncateToInt(
    const float value
  ) noexcept
  {
    constexpr float kInt32Bound = 2147483648.0f;
    if (!(value > -kInt32Bound - 1.0f && value < kInt32Bound)) {
      return static_cast<std::int32_t>(0x80000000u);
    }
    return static_cast<std::int32_t>(value);
  }
  /**
   * The same for `fistp qword` under round-toward-zero (math_randomseed): the integer indefinite 0x8000000000000000 for
   * NaN or a value outside the int64 range.
   */
  [[nodiscard]] inline std::int64_t TruncateToInt64(
    const float value
  ) noexcept
  {
    constexpr float kInt64Bound = 9223372036854775808.0f;
    if (!(value >= -kInt64Bound && value < kInt64Bound)) {
      return static_cast<std::int64_t>(0x8000000000000000ull);
    }
    return static_cast<std::int64_t>(value);
  }
  /**
   * A double multiply rounds twice (53 bits, then 24) and can land one float
   * away.
   */
  [[nodiscard]] float MulTwisterWord(float factor, std::uint32_t word) noexcept;
  /**
   * `lower + (upper - lower) * word * 2^-32` exactly as CRandomStream::FRand forms it: the word loaded as above, then
   * the range, the product, the 2^-32 scale and the sum all on the x87 stack under 24-bit precision control.
   */
  [[nodiscard]] float TwisterWordInRange(float lower, float upper, std::uint32_t word) noexcept;

  /**
   * A pure-float `scale = max / sqrtf(lenSq)` rounds the scale to 24 bits before the multiplies, so each component can
   * land one ulp away from the engine's single rounding - enough to drift a lockstep simulation's path nodes.
   */
  void ScaleVectorByMaxLengthX87(float& x, float& y, float& z, float maxLength) noexcept;

  /** QuatToAxisAndAngle is the same chain with length 1 (`fld1; fdivrp`). */
  void ScaleVectorToLengthX87(float* destLanes, const float* sourceLanes, float lengthSq, float targetLength) noexcept;

  /**
   * `dest[i] = source[i] * scale` with each product formed on the x87 stack and stored once: under 24-bit precision
   * control that rounds the mantissa first and the float exponent range second.
   */
  void ScaleVectorX87(float* destLanes, const float* sourceLanes, float scale) noexcept;

  /**
   * The radius of an oriented box along `axisLanes` (not required to be unit length):
   * `(|axis.A2|*e2 + |axis.A1|*e1) + |axis.A0|*e0`, each dot summed (y, z) then x.
   */
  [[nodiscard]] float BoxRadiusOnAxisX87(const float* boxLanes, const float* axisLanes) noexcept;

  /**
   * The MSVC8 CRT's `fmod` (`_CIfmod`, x87 table dispatch): a zero dividend returns +0 for a finite non-zero divisor,
   * where the modern CRT keeps the dividend's sign (`fmod(-0, y) == -0`).
   */
  [[nodiscard]] double fmod(double x, double y) noexcept;

  /**
   * The MSVC8 CRT's `frexp`. A zero of either sign returns +0 with exponent 0 (`_decomp` answers zero with the `fldz`
   * it compared against), where the modern CRT keeps -0.
   */
  [[nodiscard]] double frexp(double x, int* exponent) noexcept;

  /**
   * For the integer form the exact product needs up to 55 bits. Computed in
   * software, so x86 and x64 give the same bits.
   */
  [[nodiscard]] float MultiplyX87(float a, float b) noexcept;
  [[nodiscard]] float MultiplyIntegerX87(std::int32_t integer, float factor) noexcept;

  /**
   * Under 24-bit precision control the sum rounds its mantissa to single but keeps the extended exponent, so it cannot
   * overflow to infinity before the halving brings it back into float range.
   */
  [[nodiscard]] double HalfSumX87(float a, float b) noexcept;
  [[nodiscard]] float HalfAbsDifferenceX87(float minuend, float subtrahend) noexcept;

  /**
   * In float, a short source (|s| ~ 1e-18 against |t| ~ 100) overflowed the ratio and returned infinities where the
   * engine returns a vector of length
   */
  void ScaleVectorToLengthOfX87(
    float* destLanes,
    const float* sourceLanes,
    const float* targetLanes,
    float sourceLengthSq
  ) noexcept;

  // Terrain interpolation uses the simulation's 24-bit x87 arithmetic.
  [[nodiscard]] float BilinearHeight(float h00, float h01, float h10, float h11, float fracX, float fracZ) noexcept;

  [[nodiscard]] float
  SubtractBilinearHeight(float top, float h00, float h01, float h10, float h11, float fracX, float fracZ) noexcept;

  /**
   * With intrinsics on, MSVC8 expanded the engine's float trig to the x87 transcendental instructions: `sinf` is
   * `fld; fsin`, `cosf` is `fld; fcos`, the float `atan2` is `fld; fld; fpatan`.
   */
  [[nodiscard]] float sinf(float x) noexcept;
  [[nodiscard]] float cosf(float x) noexcept;
  [[nodiscard]] float tanf(float x) noexcept;
  [[nodiscard]] float atanf(float x) noexcept;
  [[nodiscard]] float atan2f(float y, float x) noexcept;
  // First angle is stored as float; the second stays in x87 through subtraction.
  [[nodiscard]] float Atan2Difference(float firstY, float firstX, float secondY, float secondX) noexcept;
  // Inlined `fsin`/`fcos` results stay unrounded on the x87 stack and only their product rounds, under 24-bit precision
  // control: sin(sinArg) * cos(cosArg) and cos(firstArg) * cos(secondArg).
  [[nodiscard]] float Atan2Plus(float y, float x, float addend) noexcept;
  [[nodiscard]] float SinTimesCos(float sinArg, float cosArg) noexcept;
  [[nodiscard]] float SinOfProductTimes(float a, float b, float factor) noexcept;
  void SlerpSphericalBlend(
    float* outLanes,
    const float* q1Lanes,
    const float* rhsLanes,
    float angle,
    float oneMinusT,
    float t
  ) noexcept;

  /**
   * MSVC8's /Oi intrinsic expansions of `exp`, `log` and `log10`, as the engine's Lua math library inlines them.
   * `fyl2x`/`f2xm1` ignore precision control.
   */
  [[nodiscard]] float IntrinsicExp(float x) noexcept;
  [[nodiscard]] float IntrinsicLn(float x) noexcept;
  [[nodiscard]] float IntrinsicLog10(float x) noexcept;
  /**
   * `log(x) / log(base)` with both /Oi `log` intrinsics inlined (`fldln2; fxch; fyl2x` twice, then `fdivp`), only the
   * quotient does. Rounding `IntrinsicLn(x)` to float first can land one float away.
   */
  [[nodiscard]] float IntrinsicLnQuotient(float x, double base) noexcept;
  /**
   * `log(numerator / denominator) * scale` with the /Oi `log` intrinsic inlined, as HaStar's edge-cost quantizer forms
   * it: `fld; fdiv; fldln2; fxch; fyl2x; fmul; fstp`.
   */
  [[nodiscard]] float ScaledLnQuotient(float numerator, float denominator, float scale) noexcept;
  [[nodiscard]] float CosTimesCos(float firstArg, float secondArg) noexcept;

  /**
   * Except for the legacy-dispatched acos overload below, these float functions go through a double routine and round
   * once, which is what the x86 CRT's own float overloads do.
   */
  [[nodiscard]] float asinf(float x) noexcept;
  [[nodiscard]] float acosf(float x) noexcept;
  // Legacy CRT dispatch: the engine's /sse2 option selects the SSE lane;
  // simulation otherwise uses x87 arithmetic with single precision control.
  [[nodiscard]] double acos(double x) noexcept;
  /**
   * The MSVC8 CRT's `asin` (`_CIasin`) under the same dispatch as `acos`. With the SSE2 lane off (the game's setting)
   * |x| <= 1 takes the x87 body: atan2(x, sqrt((1 + x) * (1 - x))), whose adds.
   */
  [[nodiscard]] double asin(double x) noexcept;
  /**
   * The MSVC8 CRT's `pow` (`_CIpow`) under the same dispatch as `acos`. With the SSE2 lane off (the engine's default) a
   * positive finite base takes the x87 body: `fyl2x`, then `frndint`/`f2xm1`/`fscale`.
   */
  [[nodiscard]] double pow(double x, double y) noexcept;
  [[nodiscard]] float expf(float x) noexcept;
  [[nodiscard]] float logf(float x) noexcept;
  [[nodiscard]] float powf(float x, float y) noexcept;

  /**
   * Drop-in spellings for `std::sin` and friends with the same overload resolution: a `float` argument takes the
   * functions above, anything else (double, mixed or integral arguments) forwards to `std::` unchanged.
   */
  [[nodiscard]] inline float sin(
    const float x
  ) noexcept
  {
    return sinf(x);
  }
  [[nodiscard]] inline float cos(
    const float x
  ) noexcept
  {
    return cosf(x);
  }
  [[nodiscard]] inline float tan(
    const float x
  ) noexcept
  {
    return tanf(x);
  }
  [[nodiscard]] inline float atan(
    const float x
  ) noexcept
  {
    return atanf(x);
  }
  [[nodiscard]] inline float asin(
    const float x
  ) noexcept
  {
    return asinf(x);
  }
  [[nodiscard]] inline float acos(
    const float x
  ) noexcept
  {
    return acosf(x);
  }
  [[nodiscard]] inline float exp(
    const float x
  ) noexcept
  {
    return expf(x);
  }
  [[nodiscard]] inline float log(
    const float x
  ) noexcept
  {
    return logf(x);
  }
  [[nodiscard]] inline float atan2(
    const float y,
    const float x
  ) noexcept
  {
    return atan2f(y, x);
  }
  [[nodiscard]] inline float pow(
    const float x,
    const float y
  ) noexcept
  {
    return powf(x, y);
  }

  /**
   * `sqrt((z*z + y*y) + x*x)` of `lanes` with the squares, the sum and the `fsqrt` all on the x87 stack and one float
   * store at the end.
   */
  [[nodiscard]] float VectorLengthZYXX87(const float* lanes) noexcept;

  // Plan WPL.11: no generic forward to the host's libm. Any other argument type is an error
  // here instead of a host call (or a silent conversion to the float overloads above); the
  // caller picks the engine function or, outside the sim, `std::` by name.
  template <class T>
    requires(!std::is_same_v<T, float>)
  float sin(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float>)
  float cos(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float>)
  float tan(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float>)
  float atan(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float> && !std::is_same_v<T, double>)
  float asin(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float> && !std::is_same_v<T, double>)
  float acos(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float>)
  float exp(T x) = delete;
  template <class T>
    requires(!std::is_same_v<T, float>)
  float log(T x) = delete;
  template <class Y, class X>
    requires(!(std::is_same_v<Y, float> && std::is_same_v<X, float>))
  float atan2(Y y, X x) = delete;
  template <class B, class E>
    requires(!(std::is_same_v<B, float> && std::is_same_v<E, float>))
  float pow(B base, E exponent) = delete;
} // namespace fa
