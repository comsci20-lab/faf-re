// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/utils/SharedPtrUtils.h"
#include "../../legacy/containers/String.h"
#include "../../legacy/containers/Vector.h"
#include "ESquadClass.h"
#include "SSTIArmyConstantData.h"
#include "SSTIArmyVariableData.h"
#include "moho/math/Vector2.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class Sim;
  class CInfluenceMap;
  class CAiBrain;
  class CAiReconDBImpl;
  class CEconomy;
  class CArmyStats;
  class CPlatoon;
  class CArmyImpl;
  class UserArmy;
  class Unit;
  enum EAlliance : std::int32_t;
  struct ArmyPool;

  /**
   * The army's replicated state: one `SSTIArmyConstantData` and one
   * `SSTIArmyVariableData`, and nothing else.
   *
   * This class is NOT polymorphic: every accessor reads its payload at `this`,
   * and `CArmyImpl` places it after `SimArmy`'s vfptr.
   *
   * `SimArmy` introduces the vtable. Because `SEconTotals` holds two u64
   * storage lanes this class is 8-byte aligned, so the base sits after
   * `SimArmy`'s vfptr and four bytes of padding.
   *
   * Declaring the army interface's pure virtuals here instead made this class
   * polymorphic and moved every accessor's `this` eight bytes
   * short of the payload. `IsEnemy` then read the tail of `mAllies`, returned
   * false for every real enemy, and `FindBestEnemy` discarded every target --
   * no unit ever auto-acquired, explicit attack orders were dropped on arrival,
   * and structures were never targeted.
   */
  class IArmy
  {
  public:
    static scfa::RType* sType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Constructs the two replicated payload members in declaration order:
     * `SSTIArmyConstantData` then `SSTIArmyVariableData`.
     */
    IArmy();

    /**
     * Destroys `mVarDat` then `mConstDat`. Non-virtual: reached only through
     * `SimArmy`'s destructor.
     */
    ~IArmy();

    /**
     * Deserializes the fixed `SSTIArmyConstantData` and
     * `SSTIArmyVariableData` lanes of the IArmy payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes the fixed `SSTIArmyConstantData` and
     * `SSTIArmyVariableData` lanes of the IArmy payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Resolves alliance relation against `other` using the neutral/ally/enemy
     * relation bitsets, defaulting to neutral.
     */
    [[nodiscard]] EAlliance GetAllianceWith(const IArmy* other) const;

    /**
     * Returns whether `armyIndex` is present in the enemy relation bitset.
     */
    [[nodiscard]] bool IsEnemy(std::uint32_t armyIndex) const;

    /**
     * Returns the constant-data civilian flag.
     */
    [[nodiscard]] bool IsCivilian() const;

  public:
    SSTIArmyConstantData mConstDat;
    SSTIArmyVariableData mVarDat;
  };


} // namespace moho
