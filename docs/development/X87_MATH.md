# x87 math

The 2007 game computed parts of its simulation on the x87 floating-point unit, and those results decide what every player's machine computes. This page describes how the engine gives the same bits on a processor without that unit.

- [Layers](#layers)
- [Reference: Intel](#reference-intel)
- [The procedures](#the-procedures)
- [Fast paths](#fast-paths)
- [Compiler settings](#compiler-settings)
- [Measured agreement](#measured-agreement)
- [Checks](#checks)
- [Not proved](#not-proved)

## Layers

| Layer | Responsibility | Owner |
|---|---|---|
| Routine interface | The names and signatures the simulation calls | [`X87Routines.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Routines.h) |
| Hardware routines | The retail instruction sequences on an x87 unit | [`X87Math64.S`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Math64.S), and [`X87Math64.asm`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Math64.asm) on Windows |
| Software routines | The same sequences, instruction by instruction, without the unit | [`x87`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87), behind [`X87Soft.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Soft.h) |
| Selection | One of the two per build: software where the target has no x87 unit, or with `SCFA_SOFT_X87` | [`ScfaX87.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaX87.cmake) |
| Entry points | The conditions around the routines: domain errors, signs, conversions to integers | [`X87Math.cpp`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Math.cpp) |

Inside the software routines:

| Folder | Responsibility | Files |
|---|---|---|
| [`x87/common`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87/common) | What the folders below rest on: wide integers, the bits of a `double`, the host's operations, Intel's constants | `HostFp.h`, `IeeeBits.h`, `IntelConstants.h`, `LaneOrder.h`, `WideInt.h` |
| [`x87/intel`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87/intel) | An x87 register (`Ext`: a 64-bit significand, extended exponent, NaN rules), its conversions and its arithmetic, which rounds each exact result once | `Register.h`, `Round.h`, `Convert.h`, `Arithmetic.h` |
| | The transcendental instructions: Intel's own procedures (`microcode`) on finite operands, with their register widths and roundings, and the fixed results for zeros, infinities and NaNs | `MicroOps.h`, `Trig.h`, `Atan.h`, `Log.h`, `Exp.h` |
| [`x87/model`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87/model) | The retail instruction sequences on those registers. They define every result | `Trig.h`, `Angles.h`, `LogExp.h`, `Arithmetic.h` |
| [`x87/fast`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87/fast) | The approximations, one file each with its constants | `TrigKernel.h`, `AtanKernel.h`, `AtanTables.h`, `LogKernel.h`, `LogTable.h`, `ExpKernel.h`, `Binary64.h`, `Constants.h` |
| | The errors and margins of the approximations, and whether one settles the stored result | `ErrorBound.h`, `Decide.h`, `Round24.h` |
| | The routines in a few operations of the processor. Each gives the model's bits or declines | `TrigAttempt.h`, `AnglesAttempt.h`, `LogExpAttempt.h`, `ArithmeticAttempt.h` |
| [`x87`](https://github.com/Draiget/scfa-re/tree/master/src/legacy/math/x87) | The entry points: the fast routine first, then the model | `X87SoftTrig.cpp`, `X87SoftAngles.cpp`, `X87SoftLogExp.cpp`, `X87SoftArithmetic.cpp` |

`fast` and the two folders of the model never include each other, so an error in one side cannot hide in the other, which it is compared with. [`X87Includes.h`](https://github.com/Draiget/scfa-re/blob/master/cmake/gates/X87Includes.h) checks it, and that each file is included only where it belongs. The tests also compile each header alone.

## Reference: Intel

Addition, subtraction, multiplication, division and square root have, where the operation is valid, one correctly rounded result for a given precision and rounding control, so every x87 unit without a fault agrees on it. The transcendental instructions do not: their last bit depends on the processor. Of the first 131,072 `acos` inputs of `scfa_math_dump`, Intel and AMD EPYC store a different `double` for four ([measurement](https://github.com/Draiget/scfa-re/issues/623#issuecomment-7686008278)).

The reference is Intel, because [`golden.txt`](https://github.com/Draiget/scfa-re/blob/master/tests/math_dump/golden.txt) holds Intel's results. The outputs AMD gives instead are listed in [`cpu_variants.txt`](https://github.com/Draiget/scfa-re/blob/master/tests/math_dump/cpu_variants.txt).

Intel's transcendental instructions are not correctly rounded in their 64th bit, so a more accurate function does not reproduce them. The software follows the procedure instead of the mathematical function.

## The procedures

Registers hold 67-bit significands. Every operation truncates to 67 bits unless a step says "at 64 bits", which means rounded to nearest, ties to even. The instruction's result is rounded once, at 64 bits.

A *chain* evaluates a polynomial from its highest term: each product is truncated, each sum rounded at 64 bits. *Two halves* means one chain for the even terms and one for the odd, both in the square of the variable.

Zeros, infinities and NaNs never enter these procedures; the instruction's fixed results for them are returned first.

### `fpatan`, step by step

1. **Quotient.** `n / d` is the smaller magnitude over the larger, so `t = n / d` is in [0, 1].
2. **Table entry.** `k` is `32 t` rounded to the nearest integer, halves down. Below `t = 3/64`, `k = 0`.
3. **Remainder.** `r = (t - k/32) / (1 + t k/32)`. Numerator and denominator are formed exactly and truncated, then divided. For `k = 0`, `r` is the truncated quotient.
4. **Square.** `w = r²`, with one factor cut to its top 64 bits and the product rounded to nearest at **64 bits**. `w2 = w²`, truncated.
5. **Series.** Two halves, each evaluated from its highest term, every sum in them truncated:

   | | `even` | `odd` |
   |---|---|---|
   | `k = 0` | `c3 + w2 (c7 + w2 c11)` | `c5 + w2 (c9 + w2 c13)` |
   | `k > 0` | `c3 + w2 c7` | `c5 + w2 c9` |

   The two rows use different coefficients. The series is skipped when `|r|` is below 2^-40.
6. **Tail.** `even + odd w`, rounded to nearest-even at **64 bits**, times the truncated product `w r`.
7. **Angle.** `atan(k/32) + (r + tail)`, taken from pi/2 or pi as the quadrant needs. The last addition is rounded once, to nearest-even at **64 bits**.

### `fsin`, `fcos`, `fptan`

1. **Tiny.** Below 2^-68 the angle is its own sine and tangent, and its cosine is 1.
2. **Reduction.** `|x| = N pi/2 + r` with pi truncated after 64 fraction bits and `N` the nearest integer. `r` is exact. `N mod 4` selects the function and the sign.
3. **`|r| < 1/4`.** `q = r²`.
   - `fsin`, `fcos`: the series in two halves, with `q²` formed from `q` and `q` cut to 64 bits. Sine is `r + r s`, `s` rounded at 64 bits; cosine is `1 + s`.
   - `fptan`: the same coefficients in one chain each.
4. **`|r| >= 1/4`.** `b` is the middle of `r`'s interval, 1/16 wide below 1/2 and 1/8 above. With `d = r - b`, sine is `sin b + (sin b (cos d - 1) + cos b sin d)`; cosine is formed alike.
5. **`fptan`.** Sine and cosine are truncated, then divided; the quotient is the result.

### `f2xm1`

1. **Below 2^-68** the result is `x ln 2`.
2. **`|x| < 1/4`.** `t = x ln 2`. Its square multiplies `t` truncated by `t` rounded at 64 bits. The result is `t + (t²/2 + (even + odd))`, the inner sums at 64 bits.
3. **`|x| >= 1/4`.** `c` is the middle of `x`'s interval, 1/64 wide below 1/2 and 1/32 above. The result is `(2^c - 1) + 2^c (2^(x - c) - 1)`, with `2^c - 1` from a table.

### `fyl2x`

1. **`7/8 < x < 9/8`.** `z = 2 log2(e) (x - 1) / (x + 1)`, and `log2 x = z + z s` with the series `s` in two halves. The product `z s` joins the sum unrounded.
2. **Otherwise** `x = 2^E m`, and `c` is the middle of `m`'s 1/32 interval. `log2 x` is `E + log2 c` plus a series in `v = 2 (m - c) / (m + c)`. The table holds `log2 c` as a 40-bit part, which `E` joins exactly, and a trailing part.
3. **Result.** `log2 x`, truncated, times `y`, rounded once.

### Sources

- The table and coefficients of `fpatan`, and pi, are the Pentium's constant ROM as [read from the chip by Ken Shirriff](https://www.righto.com/2025/01/pentium-floating-point-ROM.html). Its order of operations and its roundings were found by fitting candidate procedures to measured results, not read from a document of Intel's.
- The steps and constants of the other five instructions follow [softfpu](https://github.com/robertothais/softfpu/blob/ad4975304554a005e373601792739bed129bb78a/doc/transcendentals.md). [Its survey](https://x87survey.org/results) reports the same registers from every Intel processor tested, from the Pentium to Arrow Lake, and different ones from AMD's.

<details>
<summary>softfpu's licence</summary>

```text
MIT License

Copyright (c) 2026 Roberto Thais

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

</details>

## Fast paths

A routine with a transcendental instruction first runs in `double` arithmetic. The result is an approximation `v` with a known bound on its distance from the instruction's own result `Q`.

1. The routine finds the midpoint between the two stored values around `v`.
2. If `v` is farther from it than the bound, `Q` lies on the same side, so both round to the same stored value. That value is returned.
3. Otherwise the routine declines, and the exact routine runs.

This is [Ziv's strategy](https://doi.org/10.1145/114697.116813). A routine with several rounded steps decides at each of them. Infinities, NaNs and operands outside the kernels' range always go to the exact routine, and so do denormal results where the store is the rounding that is decided. So does a zero, except where the result follows from it exactly: an angle of zero, alone, in a product or in a blend, a heading along an axis, and `Pow` with a whole power of two as its result or a power of two with an exponent of whole halves. `IntrinsicExp` answers arguments up to 87 in size, whose results are normal floats.

The bound covers three errors: the kernel's own, the roundings after it, and 2^-62 per instruction for the distance between `Q` and the true function.

The fast paths need a fused multiply-add instruction, because the bounds assume one rounding. A build for a processor without it, such as baseline x86-64, runs the exact routines only.

### The kernels

A stored `float` needs an approximation good to about 2^-40: at that bound some thirty calls in a million are too close to a midpoint, and each costs a few hundred cycles, so 0.01 cycles a call. What is more exact than that is work without a use. Every kernel therefore computes in single doubles, without the low halves of an exact calculation, except where a sum may cancel most of the result or the result is stored as a `double`.

| Kernel | How | Tables |
|---|---|---|
| Sine, cosine | The angle less a multiple of pi/2, then one polynomial of five terms. The row of the quadrant holds its coefficients, the choice of sine or cosine, and the sign, so nothing is selected or negated afterwards. For both at once, the same with two rows in the two lanes of a register | 256 bytes, 512 for both |
| Arctangent | The operands turned back by the nearest of 34 angles, `t = (y cos g - x sin g) / (x cos g + y sin g)`. The angle is chosen by the difference of the two floats' bits, which is nearly the logarithm of their quotient, so there is one division and no exchange of the operands. An `x` below 2^-122 in size, zero excepted, is declined: a denormal `y` looks larger than it is there and would get a turn beyond its angle. Then `g` plus a polynomial of three terms, four for a sum | 1,088 bytes |
| Arccosine, arcsine | The same turn. The operands already lie on a circle whose radius differs from 1 by the root's rounding alone, so it needs no division: both are scaled by that difference, and the turned sine goes into a polynomial of three terms | the same |
| Logarithm | The factor `1/c` of one of 64 intervals and a polynomial of four terms, six for the exponent of a power | 1,024 bytes |
| Power | 128 steps an octave and a polynomial of three terms. The step's octave is added to the exponent as an integer | 1,024 bytes |

The coefficients give the least largest error over the kernel's range (Remez exchange), not the Taylor series: the same terms are worth six to nine bits more.

### Error bounds

A margin bounds the distance to the value that the exact routine hands to the same rounding. Margins are relative, or in units of the last place of the approximated `double` (ulps). An ulp is 2^-53 to 2^-52 of the value, so a margin of n ulps guarantees only n · 2^-53. The errors below are in units of 2^-53, relative.

| Routines | Error to cover | Margin |
|---|---:|---|
| `Sinf`, `Cosf`, `SinCosf` | 694.1 | 1,024 ulps |
| `Tanf` | 750.1 | 1,024 ulps |
| `SinTimesCos`, `CosTimesCos` | 1,389.1 | 2,048 ulps |
| `SinOfProductTimes`, `SlerpSphericalBlend` | 695.1 at each decision | 1,024 ulps |
| `Atan2f` | 3,132.1 | 8,192 ulps |
| `Acosf`, `Asinf` | 989.1 | 1,024 ulps |
| `Atan2Plus`, `Atan2Difference` | 60.8 of the angle, 2 of the sum | 2^-47 of the angle and 2^-51.9 of the sum |
| `Atan2Difference`, second attempt | 2^-61.83, relative, for each angle | 1 ulp of the first angle's high half, then 2^-61.75 of the second and 2^-51.9 of the difference |
| `IntrinsicLn`, `IntrinsicLog10`, `ScaledLnQuotient` | 3,086.6 | 8,192 ulps |
| `IntrinsicLnQuotient` | 6,169.1 | 8,192 ulps |
| `IntrinsicExp` | 1.5 for the argument, 3,806.1 for the power | 4 ulps, 8,192 ulps |
| `Pow` | 12.7 for the exponent, 3,806.1 for the power | 2^-49.3, 8,192 ulps |
| `Acos`, `Asin` | 2^-61.83, relative | 2^-61.75 |

A margin that is a power of two is one addition and one comparison of the bits above it.

Each error is a sum. The terms are constants beside the margins in [`ErrorBound.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/x87/fast/ErrorBound.h), rounded up, and the compiler checks every sum against its margin.

Derived, by a forward error analysis:

- **Truncation** of the polynomials: 47 for the sine, 690 for the cosine, 3,074 for the arctangent (2.7 for a sum), 924 for the arccosine and arcsine with the second order of their scaling, 3,075 for the logarithm (0.1 for a power's exponent) and 3,802 for the power. The errors are evaluated at 95 digits over the kernel's range, relative to the result.
- **Evaluation and tables:** the roundings of the polynomial and of the table's entries, bounded over small intervals of the reduced operand, with every table entry: 4.0 for the sine, 3.6 for the cosine, 57.4 for the arctangent, 64.5 for the arccosine and arcsine, 8.5 for the logarithm, 2.1 for the power. `ErrorBound.h` rounds them up.
- **Reduction:** one rounding, counted above. The fast and the exact routine take the same exact remainder by Intel's 66-bit pi. Near an odd multiple of pi/4 they may choose neighbouring quadrants, which shifts the angle by 2^-68.7.

Measured:

- **The instructions:** 2^-62 each, against the true function; the evidence is below.

The allowance is measured, not derived. The second attempt of `Atan2Difference` and the `double` `Acos` and `Asin` rest on it. The margin of every other decision of an instruction's result would hold more than 100 times as much.

The measured 2^-62 allowance is about twice what the instructions need:

- `fpatan` lies within 2^-63.67 of the true arctangent on every case measured: every float for `asin`, and 400 million random operands.
- `fsin`, `fcos`, `fptan`, `fyl2x` and `f2xm1` are at most one unit in the 64th bit from the correctly rounded value, which is less than 2^-62. Measured on 490 million operands spread over the floats and, for `fyl2x`, random doubles.

`Acosf` and `Asinf` stand for the double routine followed by a store as a float, two roundings after the instruction's. They need no extra margin: the ends of a float's rounding interval are doubles, so the store as a double never carries a value across one.

### Arithmetic routines

A register keeps 24 bits and a 15-bit exponent. A `float` operation keeps the same 24 bits, so the two differ only where a step leaves the `float` range. The routines check their results for that instead of reading the processor's status flags: a compiler may evaluate an operation on constants itself, and then no flag is raised.

- **Sums** lose nothing at the lower end: a sum of two floats that is denormal is exact.
- **Products and quotients** may lose bits when the result is 2^-126 or smaller and no operand is zero. 2^-126 itself counts, since a smaller value can round up to it. Such a loss changes no sum that is 2^-100 or larger.
- **Overflow** shows as an infinity or a NaN in the result.

A routine whose check fails runs again on registers.

### Calls that reach the exact routine

Measured on an Apple M4 with the processor's own counters, only on its performance cores.

Operands spread evenly over the ranges a game uses, 16.8 million per row.

| Routine | Calls per million that the fast path leaves | Cycles of one such call |
|---|---:|---:|
| `Sinf` | 4.0 | 302 |
| `Cosf` | 4.2 | 288 |
| `Tanf` | 3.9 | 436 |
| `Acos`, a `double` | 3321 | 565 |
| `Asin`, a `double` | 3332 | 599 |
| `Acosf` | 5.0 | 503 |
| `Asinf` | 4.4 | 509 |
| `Atan2f` | 29.7 | 352 |
| `Atan2Plus` | 0.4 | 360 |
| `Atan2Difference` | 31.2 | 66 (its second attempt) |
| `Pow` | 42.3 | 779 |
| `IntrinsicExp` | 34.5 | 455 |
| `IntrinsicLn` | 31.1 | not measured |
| `IntrinsicLog10` | 31.4 | 324 |
| `IntrinsicLnQuotient` | 31.1 | 699 |
| `ScaledLnQuotient` | 32.2 | 411 |
| `SinTimesCos` | 6.8 | 578 |
| `CosTimesCos` | 7.5 | 587 |
| `SinOfProductTimes` | 3.9 | 330 |
| `SlerpSphericalBlend` | 12.5 | 1085 |
| The arithmetic routines | 0 | - |

Operands a game repeats, one million per row. Cycles are the average of a whole call.

| Operands | Calls per million that reach the exact routine | Cycles |
|---|---:|---:|
| Equal headings | 1,454 | 78 |
| Equal headings, one scaled | 1,400 | 82 |
| Headings within 1e-4 rad | 4 | 21 |
| Headings within 1e-6 rad | 124 | 65 |
| One heading along an axis | 0 | 24 |
| Both headings along +z | 0 | 23 |
| `Sinf` of 0 | 0 | 5 |
| `Atan2f` along an axis | 0 | 12 |
| `Acosf` of 0 | 0 | 9 |
| `Acosf` of 1 and -1 | 500,000 | 22 |
| `SinTimesCos`, sine of 0 | 0 | 10 |
| `SinOfProductTimes`, zero factor | 0 | 9 |
| `Pow`, 2^k to whole halves | 0 | 20 |
| `Pow`, whole numbers to 2 or 0.5 | 0 | 16 |
| `Pow`, any to 0 | 0 | 15 |
| Slerp at t = 0 or 1 | 10 | 24 |

- **A length of zero** is a unit told to stop. Its factor is an exact zero, not a lost value. The exact routine takes about 190 cycles for it, so a step of its own answers it. That step lies in a separate function: the test for it costs a call with any other length nothing. `X87Fast.ZeroLengthsAndHeadingsKeepTheirSigns` and `X87Fast.StructuredOperandsStayWithinBudget` guard it.
- **What still reaches the exact routine** costs too little per call for another step. In the general ranges that is at most 0.02 cycles per call, except about 2 for the `double` `Acos` and `Asin`, which the engine does not call.
- **Not measured:** how often a game passes each of these operands.

### Keeping the margins

- **Decision:** each margin in [`ErrorBound.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/x87/fast/ErrorBound.h) is at least the sum of the errors above. It is never fitted to the inputs that happen to pass.
- **Measurement:** `scfa_x87_fast_proof` compares every result with the exact routine's. With `--without-margin` it must report differences.
- **Guard:** `X87Fast.KernelsStayWithinTheirMargins` measures the errors of the arctangent and the logarithm on operands of every size: a kernel beyond its margin gives a wrong bit only near a midpoint, which 20 million random operands can miss. `X87Fast.HardCasesKeepTheExactBits` holds inputs that each routine must decline. Most give a wrong result without the margin. The others lie close to a midpoint and still have to be declined. `X87Fast.UndecidedCallsStayWithinBudget` holds the number of calls that decline, so a margin that grows is seen too.
- **To change it:** derive the new bound, run the whole proof, then update the margin, this table and the guards together.

## Speed of the exact model

The exact model decides what a fast path cannot, so its time matters for those calls and for processors without a fused multiply-add.

| Routine | Cycles per call |
|---|---:|
| `Sinf`, `Cosf` | 325 |
| `Tanf` | 492 |
| `Atan2f` | 352 |
| `Acos` | 530 |
| `IntrinsicLn` | 344 |
| `IntrinsicExp` | 428 |
| `Pow` | 734 |

Measured on an Apple M4 with `scfa_x87_stage_bench`, whose rows named `model` call the exact routines: the least of five runs, each call waiting for the one before.

- **Division:** [`WideInt.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/x87/common/WideInt.h) multiplies by one reciprocal, after [Möller and Granlund](https://doi.org/10.1109/TC.2010.143). A quotient takes 17 ns. The compiler's 128-bit `/` is a library call on these processors and is needed twice for one: 196 ns. **shape** ([Compiler settings](#compiler-settings)) fails when the logarithm calls it.
- **Rounding:** a product's top bit has two possible places, and a sum loses no bits while the exponents are within 60, so neither needs the general case.
- **Exactness:** each step gives the same register as the general case. The division's test checks quotient * divisor + remainder, which only the right result satisfies.

## Compiler settings

The settings below exist for speed. None changes a stored bit, and none needs an instruction that a supported processor lacks. Those with the effect "none" stay on for compilers, processors and callers not measured here.

The rows `FOR x87` in [`cmake/settings`](https://github.com/Draiget/scfa-re/blob/master/cmake/settings/fast.cmake) are the only place of the options that these files have for themselves. [`cmake/ScfaX87Codegen.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaX87Codegen.cmake) gives them to the entry files, as properties. They follow the options of the target and the directory, so they win over them, and every target that compiles them gets the same ones.

**Nothing to pass.** The build sets these options itself, in every configuration and with every preset. It stops when one is missing or cancelled, also by `CMAKE_CXX_FLAGS` of your own.

| Build | x87 math |
|---|---|
| macOS and Android on ARM64 | The software, with its fast paths |
| Windows, Linux and Android on x86 | The processor's x87 unit |
| Linux and Android on x86-64 with `SCFA_SOFT_X87=ON` ([`ScfaX87.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaX87.cmake)) | The software without its fast paths, because baseline x86-64 has no fused multiply-add. For comparisons, not for play |

The Windows build has no software x87, so it refuses `SCFA_SOFT_X87`. Options that change floating-point results stop the configuration of every other build: [`ScfaCodegen.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCodegen.cmake).

Measured on an Apple M4 with the best of repeated, interleaved runs, on the fast paths of [`43069fd`](https://github.com/Draiget/scfa-re/commit/43069fdbb9536a6ea7d38a00575184da957fb011). The kernels that replaced those take about half the time, so the share a setting saves can differ now. "None" means that the machine code is the same or the time differs by less than the noise of about 2 %.

| Setting | Purpose | Measured effect | Guard |
|---|---|---|---|
| Constants loaded from aligned tables (`Loaded()`, `Constants`) | A compiler tuned for a processor that fuses `mov` and `movk` [builds each constant from up to five instructions](https://github.com/llvm/llvm-project/issues/229238) instead of one load | `IntrinsicExp` 3.07 to 2.79 ns, `IntrinsicLn` 2.21 to 1.94, `IntrinsicLnQuotient` 3.19 to 2.71, `SinTimesCos` 4.90 to 4.40, `SlerpSphericalBlend` 14.9 to 14.0 | shape |
| Entries and rows of the tables as large as a power of two, tables aligned to 128 | A lookup touches one cache line | none | `static_assert` beside each kernel's constants |
| Forwards in `X87MathSoft.h` | The engine calls the routine itself, not through two functions | With the tables, through the engine's names: `sinf` 2.95 to 2.58 ns, `IntrinsicLn` 2.58 to 1.87, `IntrinsicExp` 3.75 to 2.70 | layers |
| `Tanf`, `Pow`, `SinOfProductTimes`, `SinCosf` and `Atan2Difference` end in a jump to a cold function with their own operands (`X87SoftTrig.cpp` and the other entry files) | The common path keeps nothing across a call and stores no register. The rare path, at most 24 of a million random calls, computes again | Cycles per call: `Tanf` 14.1 to 12.5, `Pow` 19.2 to 18.5, `SinOfProductTimes` 14.1 to 13.2, `SinCosf` and `Atan2Difference` the same with 6 and 9 instructions fewer | shape |
| `ScaleVectorToLength`, `ScaleVectorMaxLength` and `ScaleVectorToLengthOf` leave a length of zero to such a function | The test for it costs a call of any other length nothing | Cycles per call: 10.1 to 8.8, 10.5 to 9.4 and 11.1 to 10.8. A length of zero takes 11 instead of 186 in the exact routine | shape |
| `RoundToInt` in `X87Soft.h` | Its body is shorter than a call | 1.33 to 0.62 ns, with the forward | layers |
| `noexcept` on the C names of `X87Routines.h` | A `noexcept` caller needs no landing pad and no stack frame | not measured alone; applies to the x87 unit's routines too | `static_assert` in `X87Math.cpp` |
| `hot` on the routines, `cold` on the exact fallbacks | The fast paths lie together, the exact model elsewhere | none | shape, layers |
| `-O3` | The compiler's highest level that keeps IEEE arithmetic | none | commands |
| `-mllvm -inline-threshold=5000` | The exact model in few functions, in the cold section | Against the compiler's own limit, the exact routines that use a transcendental instruction take 4 to 11 % fewer cycles: `IntrinsicLn` 363 to 344, `IntrinsicExp` 479 to 428, `Pow` 788 to 734. A limit of 2500 gains less, one of 10000 no more. The fast paths: none | commands |
| `-gline-tables-only` (release) | A profiler tells the kernels inlined into a routine apart | none: the code is the same byte for byte, also with ThinLTO and for Windows. Shipped programs stay as they are: the Android package is stripped, the Linux one has the x87 unit's routines | commands |
| `-fno-math-errno` | No call beside a square root's instruction | none: the kernels use builtins without `errno` | commands |
| `-falign-functions=64`, `-falign-loops=32` | Code starts on a fetch boundary | none | commands |
| `-funroll-loops` | For the exact model's loops | none | commands |
| `-fvisibility=hidden`, `-fno-semantic-interposition` (ELF) | Calls between the files are direct, and those inside one can be inlined | none | commands |
| `-fno-plt` (ELF, x86-64) | The compiler runtime is called without a jump in between | not measured | commands |
| `-fno-stack-protector`, `-ftrivial-auto-var-init=uninitialized` | No canary and no fill of locals, which a distribution or the NDK may turn on | none | commands |
| `-mno-outline` (ARM64) | No shared instruction sequence becomes a call | The fast paths: none. Without it Apple's clang moves parts of five rare cases, `TanfRare` among them, into ten shared functions | commands |

Settings that keep the bits, not the speed:

| Setting | Purpose | Guard |
|---|---|---|
| `-ffp-contract=off` last, and `#pragma clang fp contract(off)` in each header with arithmetic | No fused multiply-add the kernels did not write. The option also covers every engine file, as `X87MathSoft.h` puts a sum of squares into its callers and the pragma does not stop `-ffp-contract=fast`. The same check refuses every option there that may change a result, such as `-funsafe-math-optimizations` | commands, layers |
| `fa::AddStored` and `fa::SubtractStored` ([`X87Float.h`](https://github.com/Draiget/scfa-re/blob/master/src/legacy/math/X87Float.h)) for a sum that is stored at once | One float operation gives a finite sum the x87's bits, but ARM64 makes `inf - inf` 0x7FC00000 and the x87 0xFFC00000. A result that is not finite is formed as the register forms it | `X87Fast.StoredSumsKeepTheRegistersBits` |
| No fast-math option | The kernels split numbers into exact sums, which such an option cancels | `#error` in `HostFp.h`, commands |
| No kernel reads the processor's floating-point flags | The compiler may fold the operation that sets a flag: with its body visible, a `VectorLengthZYX` that read the flags gave infinity for {2^65, 0, 0} | layers, `x87_visible`, `x87_thinlto` |
| A fused multiply-add on every ARM64 build | Without its macro the results stay right and every call takes the exact model | `static_assert` in `HostFp.h`, `X87Fast.UndecidedCallsStayWithinBudget` |
| A product that a minus follows goes through `platform::Product` ([`NanSign.h`](https://github.com/Draiget/scfa-re/blob/master/src/platform/NanSign.h)) | On ARM64 the compiler would else make one `fnmul` of both. With a recorded profile it copies `Atan2f` and `Acosf` into their callers, and there [the check for a NaN's sign](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCheckNanSign.cmake) cannot tell it from a wrong minus. The bits and the count of instructions stay | that check, with every optimized ARM64 build of `headless`, the server and the game client |

The guards run with the other tests. **commands** and **layers** also run before the simulation is compiled, so with every program that contains it. **shape** also runs with every optimized ARM64 build of `headless` and of the game client.

- **commands**: `x87_compile_commands` ([`ScfaCheckX87Commands.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCheckX87Commands.cmake)) reads the final command of every target that compiles the kernels. A missing option fails, and so does a later one that cancels it, any other option in the command of a file the simulation links, a processor option for these files alone, and an option set in a file whose change does not start [the workflow](#the-workflow).
- **layers**: `x87_includes` ([`X87Includes.h`](https://github.com/Draiget/scfa-re/blob/master/cmake/gates/X87Includes.h)) checks which files include the kernels, and `x87_layers` ([`ScfaCheckX87Layers.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCheckX87Layers.cmake)) the marks in the sources.
- **shape**: `x87_codegen_shape` ([`ScfaCheckX87Shape.cmake`](https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCheckX87Shape.cmake), ARM64, optimized builds) reads the machine code. Each routine has a budget of instructions and of constants built from integers, calls nothing but cold functions, and has no stack frame unless it is listed. With a recorded profile an ELF compiler lays a fallback that a game runs often enough beside the hot code, so there its mark in the sources counts: `RedoBoxRadii` runs once in 500 calls of `BoxRadiiOnAxes`, and still 8.5 million times in the six games of the profile. The exact logarithm calls no division of the compiler's runtime. With link-time optimization it compiles the bitcode of each file as the linker does. `x87_codegen_shape_thinlto` does the same with the files of `x87_thinlto`, so a build without link-time optimization checks that code too. A routine with fewer than half of its budget fails too: its common path has moved into the function for rare inputs.
- **bits**: `x87_visible` and `x87_thinlto` compare the routines with the exact model where the compiler sees their bodies and constant operands.

### Left out

| Setting | Reason |
|---|---|
| `-march=native`, `-mfma`, a newer `-march` for Android | The build would stop on a supported processor. For Android the code is also the same |
| `-Xclang -target-feature -Xclang -fuse-literals`, `-mcpu=generic` on macOS | They cure the constants as well, but by a name inside the compiler or another CPU's instruction order. With the tables the first adds nothing |
| Fast-math options, `-ffp-contract=fast` | They change stored bits |
| `-ffp-exception-behavior=strict` for the whole file | Nothing reads the flags |
| The kernels inline in the engine's callers, from a header | They would be compiled with each caller's options. With link-time optimization the linker inlines a routine that is short enough, compiled with its own |
| `-mcpu`, `-mtune` or `-march` for these files alone | Link-time optimization inlines a function only into one with the same processor options. With `-mcpu=apple-m1` here, LLVM's clang, whose own default also tunes for a newer chip, kept `Sinf`, `Cosf`, `Tanf`, `Atan2f`, `IntrinsicExp` and `IntrinsicLn` as calls: 13 to 18 instructions more per call |
| Marks from a profile | A profile without link-time optimization changes no transcendental routine's time: the exact paths are already out of the way |
| `preserve_most` on the exact routines | The fast paths jump to them last, with nothing left to preserve |
| `-falign-jumps` | Clang ignores it |
| `-fomit-frame-pointer` | The fast paths have no frame. The exact ones would vanish from crash reports |
| `-fno-plt` on ARM64 | Calls of the compiler runtime would load an address first |
| `-mcmodel=tiny` | The program is larger than the megabyte it allows |

## Measured agreement

Results of an Intel Core i7-8700B against the software:

| Inputs | Compared | Count | Different |
|---|---|---:|---:|
| `fpatan`, `t < 3/64` ([first run](https://github.com/SergiusDu/scfa-re/actions/runs/49205910810), [second run](https://github.com/SergiusDu/scfa-re/actions/runs/49352433855)) | 64-bit register | 747,620 | 0 |
| `fpatan`, `t >= 3/64` ([first run](https://github.com/SergiusDu/scfa-re/actions/runs/49205910810), [second run](https://github.com/SergiusDu/scfa-re/actions/runs/49352433855)) | 64-bit register | 194,118 | 0 |
| `fpatan`, results close to a rounding edge ([run](https://github.com/SergiusDu/scfa-re/actions/runs/50907316973)) | 64-bit register | 256,000 | 0 |
| `fpatan`, operands on which the last candidate procedures disagree ([run](https://github.com/SergiusDu/scfa-re/actions/runs/50910440622)) | 64-bit register | 59 | 0 |
| `asin` ([run](https://github.com/SergiusDu/scfa-re/actions/runs/49352433855)) | stored `double` | 594,594 | 0 |
| The 58 sets of [Checks](#checks) ([first run](https://github.com/SergiusDu/scfa-re/actions/runs/50927101886), [second run](https://github.com/SergiusDu/scfa-re/actions/runs/50934490022), [third run](https://github.com/SergiusDu/scfa-re/actions/runs/50953102835)) | registers and stored results | the tables there | 0 |
| [`hard-cases.txt`](https://github.com/Draiget/scfa-re/blob/master/tests/x87_reference/hard-cases.txt) ([run](https://github.com/SergiusDu/scfa-re/actions/runs/50994456826)) | registers and stored results | 13,934 | 0 |

The rounding-edge results were used to find the procedure. The 59 operands were chosen afterwards, from 655,618,000 random ones, to tell the remaining candidates apart.

The other instructions against [softfpu's recordings of Intel hardware](https://github.com/robertothais/softfpu/blob/ad4975304554a005e373601792739bed129bb78a/tests/transcendental.rs), whole registers, finite operands, rounding to nearest. "Correctly rounded" is a function evaluated to about 106 bits and rounded once:

| Instruction | Compared | Different | Different if correctly rounded |
|---|---:|---:|---:|
| `fsin` | 2,582 | 0 | 91 |
| `fcos` | 2,651 | 0 | 127 |
| `fptan` | 2,057 | 0 | 133 |
| `f2xm1` | 2,084 | 0 | 113 |
| `fyl2x` | 1,664 | 0 | 122 |

## Checks

The checks compare the software with stored results of an Intel processor, so they need no x87 unit and never use the one of the machine they run on.

| Check | What it compares | Runs |
|---|---|---|
| `scfa_x87_soft_tests` | [`hard-cases.txt`](https://github.com/Draiget/scfa-re/blob/master/tests/x87_reference/hard-cases.txt): inputs closest to a rounding boundary and sums that cancel down to the last bit of `fpatan`'s register, with Intel's bits; special values; the routines without a transcendental instruction against the exact ones | with the simulation's other tests |
| `scfa_x87_soft_digest --check tests/x87_reference/digests.txt` | Every set below with Intel's digests, one per block of inputs. It names each block that differs | [`x87-reference.yml`](https://github.com/Draiget/scfa-re/blob/master/.github/workflows/x87-reference.yml), or by hand |
| `scfa_x87_workflow_tests` | The workflow with what it must do: [The workflow](#the-workflow) | at the start of that workflow, and with the build's other tests |
| `scfa_x87_fast_tests` | The fast paths against the exact routines, each helper against exact integer arithmetic, and the entry points in `X87Math.cpp` | with the simulation's other tests |
| `x87_visible`, `x87_thinlto` | The fast paths against the exact routines where the compiler sees bodies and constants together | with the simulation's other tests |
| `x87_compile_commands`, `x87_layers`, `x87_includes`, `x87_codegen_shape`, `x87_codegen_shape_thinlto` | How the software is compiled: [Compiler settings](#compiler-settings) | with those tests, and when the engine is built |
| `scfa_x87_soft_calls_gate` | The software routines' object calls no math library | at each build of the engine in which that object changed |
| `scfa_sim_libm_gate` ([`MathCalls.h`](https://github.com/Draiget/scfa-re/blob/master/cmake/gates/MathCalls.h)) | The simulation's object files call no `sin`, `cos`, `pow` and the like of the system, neither in a function, in code that runs at start-up, nor by an address in data. Reviewed calls stand in [`libm_allowlist.txt`](../../tests/linux/libm_allowlist.txt), one list for every system: the names of Windows are translated. It first has to refuse the calls of [`LibmGatePlanted.cpp`](../../tests/linux/LibmGatePlanted.cpp), so a check that sees nothing stops the build too | before each program with the simulation is linked, but in a debug build, one that records a profile and, for `headless` on Windows, one that hashes calls |
| `scfa_x87_fast_proof` | Fast paths against exact routines: all 2^32 floats for one-argument routines; for the rest random operands and operands close to a rounding midpoint | by hand, after a change of a fast path or a margin |
| `scfa_x87_helper_sweep` | The helpers of `scfa_x87_fast_tests` over their whole domain | by hand, after a change of one |
| `scfa_math_dump --check tests/math_dump/golden.txt` | Block hashes of the simulation's math against retail's | with `ctest`, where it is built; a shorter check with each build of `scfa_math_dump` |

### How the gates run

A gate is a check that stops the build. It runs when something that it reads has changed, and looks at what has changed alone. It must never let a build pass because of an answer that belongs to other files, another list or other tools.

```mermaid
flowchart LR
  O[objects] --> G
  L[reviewed calls] --> G
  T[compiler, nm, objdump] --> G
  F[(facts: what each object calls)] <--> G[scfa_gates]
  G --> S[stamp]
  S --> P[the program is linked]
```

| Part | What it alone answers for |
|---|---|
| [`ScfaGates.cmake`](../../cmake/ScfaGates.cmake), `scfa_gate()` | When a gate runs: its inputs, its command, its stamp |
| [`MathCalls.cpp`](../../cmake/gates/MathCalls.cpp) | What an object calls, and what it may |
| [`X87Includes.cpp`](../../cmake/gates/X87Includes.cpp) | Which source includes the software |
| [`Gates.cpp`](../../cmake/gates/Gates.cpp) | Files, processes and threads. On Android's builds it is compiled for the machine that builds |

| Case | What happens | Shown by |
|---|---|---|
| Nothing changed | No gate starts | the build itself: Ninja has no work |
| One object changed, or is new | That one is looked at | `MathGate.LooksAtTheChangedObjectAloneAndRefusesItsCall` |
| An object has other bytes, but the size of the old one | It is looked at: the digest of its bytes says what it is | `MathGate.SeesOtherBytesOfTheSameSize` |
| An object is replaced by hand and keeps the time of the old one | Not seen: Ninja starts a gate, as every step, by the times of its files. A compile, also one out of the cache, starts it | known hole |
| An object changes while a tool reads it | The build stops, and nothing is kept | `MathGate.StopsWhenAnObjectChangesWhileItIsRead` |
| The list of objects is cut | The build stops: its last line is missing | `MathGate.TheListOfObjectsIsWholeOrNothing` |
| An object is renamed or deleted | The first needs no look, the second is forgotten | `MathGate.ANewARenamedAndADeletedObject` |
| The list of reviewed calls changes | It is compared with the facts of every object | `MathGate.AChangedListIsComparedWithEveryObjectAndReadsNone` |
| The program, a tool or the target changes | Every object is looked at again | `MathGate.AnotherProgramToolOrTargetLooksAtEverythingAgain` |
| A gate refuses | It refuses at each build until the cause is gone: its stamp is deleted before it looks | `MathGate.RefusesAgainWhatNobodyCured` |
| A build ends half way, or two write at once | A file of facts is replaced whole or not at all. Its last line has the digest of the rest, and facts that do not fit it count for nothing | `MathGate.ACheckThatEndedHalfWayLeavesNothingThatCounts`, `FactsThatSomethingElseChangedCountForNothing` |
| A gate no longer sees what is planted | The build stops, and nothing is kept | `MathGate.StopsWhenItNoLongerSeesWhatIsPlanted` |

| Decision | Why | Refused |
|---|---|---|
| One step for all objects, with facts for each | To start a tool takes longer than to read an object: 856 objects take one `llvm-nm` 0.07 s, and 856 steps 0.92 s, on an Apple M4 | a Ninja step for each object |
| Facts are kept, not verdicts | The verdict is made anew of all facts each time, so a list or a refusal needs no second look | a mark "passed" for each object |
| A digest names an object | Ninja also starts a gate because a compile ran, whatever time its object has. A look that finds nothing new, digests included, takes 0.05 s | size and time |
| Every source is read for the includes | All of them take less time than to keep what each one says | facts for each source |

### Steps of `fpatan`

`X87Soft.ArctangentsAreIntels`, one of the `scfa_x87_soft_tests`, holds registers Intel leaves, and one computed case at the end for the last rounding. The recorded ones were chosen by changing one value or step of the procedure at a time and comparing with 1,183,660 recordings: the first three rows of [Measured agreement](#measured-agreement) without 14,078 samples of the first run. Every change tried that any of those recordings shows, these cases show too.

| Changed alone | Smallest power of two shown, in units of the last place, magnitude up / down |
|---|---|
| table entry from 2 on, pi, pi/2, remainder, `w`, outer sum of `even`, outer sum of `odd` for `k = 0`, every step of the tail and the angle | 1 / 1 |
| `c3` in both rows, `c5` for `k = 0` | 1 / 1 |
| `k = 0`: `c7`, `c9`, `c11`, `c13` | 2^11 / 2^9, 2^19 / 2^16, 2^31 / 2^29, 2^37 / 2^34 |
| `k > 0`: `c5`, `c7`, `c9` | 2^8 / 2^10, 2^23 / 2^24, 2^34 / 2^37 |
| `w2` | 2^11 / 2^9 |
| every other product or sum of `even` and `odd` | a product like the coefficient in it, a sum like the coefficient added, within a factor of 2 |

The coefficients and steps were changed by every power of two up to 2^61, and each from the listed one on shows. Only powers of two were tried throughout; a few sizes between them pass, because later roundings can lead back to Intel's register. Also shown: halves up, another limit of the table or the series, no cut of a factor in `w`, the other row's coefficients, one chain in place of the two halves, and another order of the tail's or the angle's operations. **Not shown** by any recording: the powers of two below the listed ones, and rounding to nearest in place of truncation inside `w2`, `even` and `odd`, the outer sum of `even` excepted.

### Every input

| Set | Inputs | Count of each |
|---|---|---:|
| `sinf`, `cosf`, `tanf`, `round_to_int`, `exp`, `ln`, `log10`, `asin`, `acos` | every `float`, the stored result | 4,294,967,296 |
| `ln_quotient_by_10` | `ln_quotient(x, 10)` for every `float` x, the stored result. 10 is the only base the simulation passes | 4,294,967,296 |
| `pow_of_10` | `pow(10, y)` for every `float` y, the stored result. The x87 routine takes doubles. Lua's `math.pow` calls it, and [`SimDriver.cpp`](https://github.com/Draiget/scfa-re/blob/master/src/moho/sim/SimDriver.cpp) for the length of a beat on the clock | 4,294,967,296 |
| `pow_squared`, `pow_square_root` | `pow(x, 2)` and `pow(x, 0.5)` for every `float` x, the stored result. Lua scripts may pass `pow` any arguments | 4,294,967,296 |
| `atan2f_over_1` | `atan2f(y, 1)` for every `float` y, the stored result: `atanf` | 4,294,967,296 |
| `fsin`, `fcos`, `fptan` | every 24-bit operand from 2^-298, the smallest product of two floats, to 2^63, where the instruction stops; the 64-bit register | 6,056,574,976 |
| `fyl2x_ln2`, `fyl2x_lg2` | every 24-bit positive operand from 2^-277 to 2^277, the range of a quotient of two floats; the register | 4,647,288,832 |
| `f2xm1` | every 24-bit operand from 2^-70 to 1; the register. Smaller ones cannot reach a result: `exp` and `pow` add 1 at 24 bits | 1,174,405,120 |
| `fpatan_asin`, `fpatan_acos` | the two registers `asin` and `acos` form from every `float` between -1 and 1 but 0, and from the 24-bit doubles between the denormal ones; the register | 2,499,805,184 |
| `fyl2x_log2` | every positive finite `float` x that is not a power of two, each with two y; the register | 4,278,189,524 |
| `fyl2x_log2_of_powers` | every normal power of two of a register but 1 (32,765), and infinity, each with four y; the register. For the powers they tell the whole number E from a logarithm one unit smaller or larger, except where \|E\| is a power of two: there all three give the same result for every y | 131,064 |
| `atan2f_edges` | every pair of floats, by ratio, whose `fpatan` lies within 32 units of the 64th bit of a value halfway between two floats; the register and the stored `float` | 390,946 |
| `atan2f_subnormal_ties` | every pair of floats, by ratio, whose y/x lies exactly halfway between two denormal floats. The arctangent is less by under one unit of the 64th bit, so the register decides which one is stored; the register and the stored `float` | 76,236,820 |

**`pow` from every `float`.** `fyl2x` gives y times a 67-bit log2(x), rounded once to 64 bits. For each x, `fyl2x_log2` takes one y whose product lies just below a rounding boundary and one just above. If the registers agree at both, Intel's log2(x) lies closer to the software's than one unit of its last bit, however many bits it has. In a test of 4,270,810 of these y, a change of 2^-20 of a unit already showed. With `f2xm1`, that settles `pow(x, y)` for every such x and any y, under two assumptions: the processor's log2(x) has 67 bits, as in the published procedure, and it does not depend on y. Without the first, a smaller difference could still show at some other y. `fyl2x_products` samples both, with 16 random 64-bit y for each of 4,193,213 x. The powers of two, whose logarithm is a whole number, have their own set, `fyl2x_log2_of_powers`.

**Why two sets for `atan2f`.** From 2^-24 up, an arctangent differs enough from y/x to come within a few units of a halfway value: `atan2f_edges` has those pairs. Below, it is y/x less at most a unit or so, and a ratio of two 24-bit numbers that is not itself a halfway value lies far from one. Only the denormal results, which have fewer than 24 bits, have ratios that equal a halfway value.

**Limits of `atan2f_edges`.** The pairs are where one wrong unit is most likely to change a stored `float`. It does not compare the registers of other pairs. The software's own `fptan` and `fpatan` select the pairs, so a change to either can change the digest by changing the inputs.

These also settle routines with several arguments whose only inexact step without one correct result is an instruction above: `sin_times_cos`, `cos_times_cos`, `sin_of_product_times`, `slerp_spherical_blend` and `scaled_ln_quotient`. The routine gives the instruction a `float`, or a product or quotient rounded to 24 bits. All its other steps are additions, multiplications, divisions and square roots, which have one correct result.

### Samples

Each is a fixed sample of 67,108,864 inputs unless stated, the same on every machine. It is not a proof.

- `atan2f`, `atan2_difference`, `atan2_plus`, `pow`, `fpatan`, `fyl2x`: two free operands, too many to enumerate.
- `fpatan_asin_of_doubles`, `fpatan_acos_of_doubles`: the same as registers, every one of the 53 bits random.
- `fyl2x_log2_of_doubles`: the two y above for 33,554,432 random doubles x, as `pow` takes them.
- `fsin_full_width`, `fcos_full_width`, `fptan_full_width`, `f2xm1_full_width`: 64-bit operands. The simulation gives these instructions 24 bits at most, so this checks the procedures, not a result it can meet.
- `fyl2x_log2_near_one`: x from 7/8 to 9/8, where the logarithm is a series without a table. All floats but 1 (3,145,727), then 13,631,488 random 64-bit x over every binade of \|x - 1\|, each with two y.
- `fyl2x_products`: the assumption above, 67,091,408 inputs.
- `asin_of_doubles`, `acos_of_doubles`: arguments that are not a `float`.
- Every other routine with several arguments, as a second check of the steps around the instructions.

### The workflow

`x87-reference.yml` starts when a pull request, or a push to master, changes a file its checks are built from: the software x87, its reference data, the checks, or the compiler and settings. Other changes do not start it, and neither do `scfa_x87_oracle` and `scfa_x87_hard_cases`, whose results are stored. It has no schedule. It builds the checks for ARM64, runs `scfa_x87_workflow_tests`, then divides the blocks of every set among as many machines as `scfa_x87_soft_digest --parts` names: the fewest parts that give no machine more cases than it may take (`kCasesPerMachine` in [`X87Parts.h`](https://github.com/Draiget/scfa-re/blob/master/tools/x87-oracle/X87Parts.h)).

**No comparison without a change.** The build job also builds `scfa_x87_soft_digest` from the base: a pull request's target branch, or master before the push. If the two programs and the two `digests.txt` are equal byte for byte, as after a comment or a rename, no machine compares. If anything fails there, or a person started the workflow, all parts run.

**A change of the workflow itself.** One that takes the workflow's own file out of `paths` does not start it. So [`linux-client.yml`](https://github.com/Draiget/scfa-re/blob/master/.github/workflows/linux-client.yml), which runs all tests, starts on that file too, and `scfa_x87_workflow_tests` holds the entry in both lists.

**Large changes.** GitHub compares `paths` with the first 3,000 changed files only ([documentation](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax#onpushpull_requestpull_request_targetpathspaths-ignore)). After a larger change, start the workflow by hand on a branch of this repository: `gh workflow run x87-reference.yml --ref <branch>`.

`scfa_x87_workflow_tests` fails when:

| Rule | Broken by |
|---|---|
| The `paths` of both triggers are the files the checks are built from, and no others: the sources and headers as the compiler lists them (`ninja -t deps`), the toolchain files as CMake lists them (`build.ninja`) | a new source, header or toolchain file that is not in the list; the test names it |
| A change starts the workflow, or a person does | another trigger, or a condition that narrows one |
| The matrix takes the parts the program names, and they hold every block of every set once, in at most 12 jobs. The list is empty only when the base has the same program and digests | a list written by hand, a command that names single sets, more cases than 12 machines may take, another base, a failure that gives an empty list, a manual start that skips |
| No job or step can be skipped or fail unseen, except the comparison when the list is empty | `exclude`, `include` or `continue-on-error`, an `if` on a step, another condition on a job, another shell, a new job, a concurrency group that pushes share |
| `digests.txt` has the sets of `X87Cases.cpp`, all of them and no others | a set added without Intel's results |
| The files of `scfa_x87_soft` are compiled once, for the simulation and the checks. Only `x87_thinlto`, a test, compiles them again | another target that compiles one |

In the workflow the rule that the files of `scfa_x87_soft` are compiled once reads the ARM64 build it compares, where the simulation must run the software and not the x87 unit.

**`ScfaPosix.cmake` is not in `paths`.** It changes often, and rarely the x87 math. A flag it adds to the software, even a known one such as `-O3` behind `-O2`, stops every build that compiles it, before the compiler runs: the software has the options of `ScfaCodegen.cmake`, the toolchain and `ScfaX87Codegen.cmake` only, in their order ([Compiler settings](#compiler-settings), **commands**).

**`X87Math.cpp` is not in `paths`.** Without an x87 unit it calls the routines above, and what it adds to them is comparisons, sign changes and operations with one correct result: products, sums, `nearbyint`. Its calls of the C library are not x87 math. `scfa_sim_math_tests` checks samples through this file. Code there that computes an x87 result in another way needs a check of its own.

### Recording Intel's results

`scfa_x87_oracle` runs the hardware routines on an Intel processor and refuses any other: AMD's `fpatan` gives other bits, and Rosetta and QEMU compute the x87 in software. An emulator can take an Intel processor's name, so before it writes a file the tool also runs the bare instructions on the hard cases recorded before, and refuses at the first other bit.

`--rehearse` as the last argument runs it on any processor. Its files are named `rehearsal-...`, so none takes the place of a recording, and their first line makes every check refuse them. Both recorders ask whether their files can be written before they compute for hours, and give only a complete file its name (`scfa_x87_files_tests`).

1. Choose the hard cases, when they should change: `scfa_x87_hard_cases <output> [<cases to add>...]`. With the present file as the cases to add, no case and no recorded result is lost.
2. On Intel, `scfa_x87_oracle fill <hard cases> <folder>`, and `scfa_x87_oracle record <set> <folder>` for each set that `scfa_x87_soft_digest --list` names.
3. Read each `mismatches-<set>.txt`: it lists the inputs for which the software gave other bits.
4. Join the `digests-<set>.txt` files into `tests/x87_reference/digests.txt`, one for each set, and copy `hard-cases.txt` there.

## Not proved

- **Angles from 2^63 up.** `fsin`, `fcos` and `fptan` return them unchanged, so `scfa_x87_hard_cases` does not rank them. The sets of the routines with one argument and the random samples of the others contain them.
- **All inputs.** `fpatan` and `fyl2x` take two 64-bit significands, too many to enumerate. "Every input" above names the operands compared in full. For the others the procedures are supported by the measurements and samples, not by a proof.
- **Other Intel processors.** All 58 sets come from one model, a Core i7-8700B. A Core Ultra 7 265KF gave the same digests for 14 of them, 59,408,121,856 cases, and the same results for 6,783 hard cases of the bare instructions, [measured by M3RT1N99](https://github.com/Draiget/scfa-re/pull/928#issuecomment-8022503747) with a program of his own. The other 44 sets ran on the first model alone. `golden.txt` also passes on the Intel processors named in [`cpu_variants.txt`](https://github.com/Draiget/scfa-re/blob/master/tests/math_dump/cpu_variants.txt).
- **Fast paths with several operands.** `Pow`, `Acos`, `Asin`, the `Atan2` routines and the products have too many operands to enumerate. They rest on the error bounds, checked on random operands and on operands close to a midpoint.
- **Arithmetic routines.** `BilinearHeight`, `BoxRadiusOnAxis`, the vector scalings and lengths rest on the argument about the `float` range, checked on operands at the edges of that range.
