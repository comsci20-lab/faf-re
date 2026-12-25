// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/containers/FastVector.h"
#include "moho/ai/IAiFormationDB.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class Sim;

  class CAiFormationDBImpl : public IAiFormationDB
  {
  public:
    /**
     * Initializes formation-DB runtime lanes, binds the concrete vtable, and
     * seeds inline storage for the formation-instance fastvector.
     */
    CAiFormationDBImpl() noexcept;

    /**
     * Tears down formation-instance vector storage, then (for deleting lane)
     * releases the concrete formation DB instance.
     */
    ~CAiFormationDBImpl() override;

    const char* GetScriptName(int scriptIndex, const EntitySetTemplate<Unit>* unitSet) override;

    int GetScriptIndex(scfa::StrArg scriptName, const EntitySetTemplate<Unit>* unitSet) override;

    void RemoveFormation(CAiFormationInstance* formation) override;

    void Update() override;

    CAiFormationInstance* NewFormation(
      const EntitySetTemplate<Unit>* unitSet,
      const char* scriptName,
      const SCoordsVec2* formationCenter,
      float orientX,
      float orientY,
      float orientZ,
      float orientW,
      int commandType
    ) override;

    /**
     * Reads serialized formation-DB members from archive lanes.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes serialized formation-DB members to archive lanes.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

  public:
    Sim* mSim;
    scfa::fastvector_n<CAiFormationInstance*, 10> mFormInstances;
  };
} // namespace moho
