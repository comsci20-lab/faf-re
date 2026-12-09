// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Primary template is undefined: triggers error when sizes differ.
template <size_t Actual, size_t Expected>
struct SizeIs;

// Specialization exists only when sizes match.
template <size_t N>
struct SizeIs<N, N>
{};

#define ABI_SIZE_MUST_BE(T, N) using T##_AbiSizeCheck = ::SizeIs<sizeof(T), (N)>
