// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <type_traits>

#include "scfa/core/containers/FastVector.h"
#include "moho/audio/HSound.h"
#include "moho/audio/SAudioRequest.h"
#include "moho/containers/TDatList.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Entity;
  class CSndParams;

  /**
   * Five pure virtuals and a virtual destructor. The class has no data members
   * of its own, so both of its special members compile to the same one
   * instruction. One belongs to this interface's own translation unit, next to
   * its scalar deleting destructor; the other sits in `CSimSoundManager`'s.
   *
   * Which of the two is the constructor and which the destructor is not
   * decidable from the bodies, because a trivial constructor and a trivial
   * virtual destructor emit the identical instruction; the addresses are
   * recorded on the members by calling convention, since a constructor that
   * other translation units call has to keep the documented `QAE`
   * (`__thiscall`) ABI.
   */
  class ISoundManager
  {
  public:
    /**
     * Nothing: the interface has no archived state. `scfa::SerSaveLoadHelper<ISoundManager>::Deserialize`
     * and `Serialize` are a bare `ret`.
     */
    void MemberDeserialize(
      scfa::ReadArchive*
    )
    {}
    void MemberSerialize(
      scfa::WriteArchive*
    ) const
    {}

    /**
     * Installs the interface vtable, which is this class's entire state.
     */
    ISoundManager();

    virtual void AddEntitySound(Entity* entity, CSndParams* params) = 0;

    virtual void DrainRequests(scfa::fastvector_n<SAudioRequest, 8>& outRequests) = 0;

    virtual TDatListItem<HSound, void>* AddLoop(HSound* sound) = 0;

    virtual TDatListItem<HSound, void>* StopLoop(HSound* sound) = 0;

    virtual void Shutdown() = 0;

    /**
     * Restores the interface vtable, which is all a base destructor with no
     * members has to do.
     */
    virtual ~ISoundManager();
  };

  static_assert(std::is_polymorphic<ISoundManager>::value, "ISoundManager must remain polymorphic");
} // namespace moho
