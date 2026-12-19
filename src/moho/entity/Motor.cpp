// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "Motor.h"

namespace moho
{
  Motor::Motor() = default;

  /**
   * Base no-op bind hook; derived motors may keep owner-specific state.
   */
  void Motor::BindEntity(
    Entity*
  )
  {}

  /**
   * Base scalar deleting destructor body.
   */
  Motor::~Motor() = default;
} // namespace moho
