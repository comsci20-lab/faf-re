// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/misc/WeakPtr.h"
#include "moho/math/Vector3.h"

namespace moho
{
  class UserEntity;

  enum class UserTargetType : std::int32_t
  {
    None = 0,
    Entity = 1,
    Position = 2,
  };

  /**
   * `moho::UserTarget`: the UI-side command target. The sim-side network form is
   * `SSTITarget`, which carries an entity id instead of a live weak reference
   * (`ConvertUserCommandTargetToSSTITarget`).
   */
  struct UserTarget
  {
    UserTarget() = default;

    /**
     * An entity target: stores `UserTargetType::Entity` and links `targetEntity` onto `entity`'s weak chain (empty for
     * a null entity). Its one caller is `ProcessCommandDrag`'s cached-target arm.
     */
    explicit UserTarget(UserEntity* entity) noexcept;

    UserTargetType targetType{UserTargetType::None};
    WeakPtr<UserEntity> targetEntity;
    moho::math::Vector3<float> position;
  };
} // namespace moho
