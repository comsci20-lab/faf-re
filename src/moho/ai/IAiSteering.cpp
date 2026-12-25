// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiSteering.h"

using namespace moho;

scfa::RType* IAiSteering::sType = nullptr;

/**
 * Initializes the IAiSteering interface base lane for derived steering
 * implementations; the second constructor lane is an equivalent alias.
 */
IAiSteering::IAiSteering() = default;

IAiSteering::~IAiSteering() = default;
