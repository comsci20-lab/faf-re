// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/misc/WeakPtr.h"
#include "moho/sim/SOCellPos.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
} // namespace scfa

namespace moho
{
  class CUnitCommand;
  class Unit;
  struct RUnitBlueprint;

  class IAiBuilder
  {
  public:
    /**
     * Initializes the IAiBuilder interface base lane for derived builders.
     */
    IAiBuilder();

    virtual ~IAiBuilder();

    [[nodiscard]]
    virtual bool BuilderIsFactory() const = 0;

    virtual void BuilderSetIsFactory(bool isFactory) = 0;

    virtual void BuilderSetUpInitialRally() = 0;

    virtual void BuilderValidateFactoryCommandQueue() = 0;

    [[nodiscard]]
    virtual bool BuilderIsFactoryQueueEmpty() const = 0;

    [[nodiscard]]
    virtual bool BuilderIsFactoryQueueDirty() const = 0;

    virtual void BuilderSetFactoryQueueDirty(bool dirty) = 0;

    [[nodiscard]]
    virtual fa::vector<WeakPtr<CUnitCommand>>& BuilderGetFactoryCommandQueue() = 0;

    [[nodiscard]]
    virtual bool BuilderIsBusy() const = 0;

    virtual void BuilderAddFactoryCommand(CUnitCommand* command, int index) = 0;

    [[nodiscard]]
    virtual bool BuilderContainsCommand(CUnitCommand* command) = 0;

    [[nodiscard]]
    virtual CUnitCommand* BuilderGetFactoryCommand(int index) = 0;

    virtual void BuilderRemoveFactoryCommand(CUnitCommand* command) = 0;

    virtual void BuilderClearFactoryCommandQueue() = 0;

    virtual void BuilderSetAimTarget(moho::math::Vector3f target) = 0;

    [[nodiscard]]
    virtual moho::math::Vector3f BuilderGetAimTarget() const = 0;

    virtual void BuilderSetOnTarget(bool onTarget) = 0;

    [[nodiscard]]
    virtual bool BuilderGetOnTarget() const = 0;

    virtual void BuilderAddRebuildStructure(const SOCellPos& cellPos, const RUnitBlueprint* blueprint) = 0;

    virtual void BuilderRemoveRebuildStructure(const SOCellPos& cellPos) = 0;

    virtual void BuilderClearRebuildStructure() = 0;

    [[nodiscard]]
    virtual const RUnitBlueprint* BuilderGetNextRebuildStructure(SOCellPos& outCellPos) = 0;

  public:
    static scfa::RType* sType;
  };

  /**
   * Allocates one `CAiBuilderImpl` for `unit` and returns it as the `IAiBuilder` interface pointer, preserving
   * null-on-allocation-failure behavior.
   */
  [[nodiscard]] IAiBuilder* AI_CreateBuilder(Unit* unit);
} // namespace moho
