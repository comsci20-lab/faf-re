// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// The box a selection command uses for a user entity: its mesh's, or the invalid box.

#include "moho/math/Box3.h"
#include "moho/collision/CColPrimitiveBox3f.h"
#include "moho/entity/UserEntity.h"
#include "moho/math/Vector3f.h"
#include "moho/mesh/Mesh.h"

namespace moho
{
  [[nodiscard]] inline const moho::math::Box3f* SelectionEntityMeshBox(
    moho::UserEntity* const entity
  )
  {
    moho::MeshInstance* const meshInstance = (entity != nullptr) ? entity->mMeshInstance : nullptr;
    if (meshInstance != nullptr) {
      meshInstance->UpdateInterpolatedFields();
      return &meshInstance->box;
    }
    return &moho::Invalid<moho::math::Box3f>();
  }
} // namespace moho
