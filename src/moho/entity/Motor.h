// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace scfa
{
  class RType;
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Entity;

  /**
   * RTTI/vtable evidence:
   * - Derived motors (MotorFallDown/MotorSinkAway) implement slot1 as Update.
   */
  class Motor
  {
  public:
    static scfa::RType* sType;

    Motor();

    /**
     * Binds/rebinds the motor to an owning entity.
     */
    virtual void BindEntity(Entity*);

    /**
     * Advances motor state for one entity tick.
     */
    virtual void Update(Entity*) = 0;

    /**
     * Base scalar deleting destructor.
     */
    virtual ~Motor();

    /**
     * No-op load callback: the base motor has no serialized fields of its own.
     */
    void MemberDeserialize(
      scfa::ReadArchive*
    ) noexcept
    {}

    /**
     * No-op save callback: the base motor has no serialized fields of its own.
     */
    void MemberSerialize(
      scfa::WriteArchive*
    ) const noexcept
    {}
  };

} // namespace moho
