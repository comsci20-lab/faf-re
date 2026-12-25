// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiReconDB.h"

using namespace moho;

scfa::RType* IAiReconDB::sType = nullptr;

IAiReconDB::IAiReconDB() = default;

/**
 * Executes the base interface destructor body; the associated deleting thunk resets the IAiReconDB vtable lane and
 * frees `this` when requested by delete flags.
 */
IAiReconDB::~IAiReconDB() = default;

/**
 * No-op checksum update hook in the base recon DB interface lane.
 */
void IAiReconDB::UpdateSimChecksum() {}
