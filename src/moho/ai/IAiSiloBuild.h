// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace scfa
{
  class RType;
}

namespace moho
{
  struct SEconValue;
  class Unit;

  enum ESiloType : std::int32_t
  {
    SILOTYPE_Tactical = 0,
    SILOTYPE_Nuke = 1,
  };

  class IAiSiloBuild
  {
  public:
    /**
     * Initializes one silo-build interface base object; the second constructor
     * lane is an equivalent alias.
     */
    IAiSiloBuild();

    virtual ~IAiSiloBuild();

    virtual void SiloUpdateProjectileBlueprint() = 0;

    [[nodiscard]]
    virtual bool SiloIsBusy(ESiloType type) const = 0;

    [[nodiscard]]
    virtual bool SiloIsFull(ESiloType type) const = 0;

    [[nodiscard]]
    virtual std::int32_t SiloGetBuildCount(ESiloType type) const = 0;

    [[nodiscard]]
    virtual std::int32_t SiloGetStorageCount(ESiloType type) const = 0;

    [[nodiscard]]
    virtual std::int32_t SiloGetMaxStorageCount(ESiloType type) const = 0;

    virtual void SiloAdjustStorageCount(ESiloType type, std::int32_t delta) = 0;

    [[nodiscard]]
    virtual bool SiloAddBuild(ESiloType type) = 0;

    virtual void SiloTick() = 0;

    virtual void SiloAssistWithResource(const SEconValue& value) = 0;

    virtual void SiloStopBuild() = 0;

  public:
    static scfa::RType* sType;
  };

  /**
   * Allocates one `CAiSiloBuildImpl` bound to `unit` and returns it as
   * `IAiSiloBuild`.
   */
  [[nodiscard]] IAiSiloBuild* AI_CreateSiloBuilder(Unit* unit);
} // namespace moho
