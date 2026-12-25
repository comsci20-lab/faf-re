// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/ai/CAiNavigatorImpl.h"
#include "moho/ai/CAiPathNavigator.h"
#include "moho/misc/WeakPtr.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
} // namespace scfa

namespace moho
{
  class CAiNavigatorLand : public CAiNavigatorImpl
  {
  public:
    CAiNavigatorLand();

    explicit CAiNavigatorLand(Unit* unit);

    ~CAiNavigatorLand() override;

    /**
     * Builds a new `CAiNavigatorLand` for an archive load and hands it back unowned; its
     * members are loaded over it afterwards.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Loads base navigator state, owned path-navigator pointer, destination-unit
     * weak link, and goal rectangle payload.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves base navigator state, owned path-navigator pointer,
     * destination-unit weak link, and goal rectangle payload.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    void SetGoal(const SAiNavigatorGoal& goal) override;

    void SetDestUnit(Entity* destinationEntity) override;

    void SetSpeedThroughGoal(bool enabled) override;

    [[nodiscard]]
    moho::math::Vector3f GetCurrentTargetPos() const override;

    [[nodiscard]]
    moho::math::Vector3f GetGoalPos() const override;

    [[nodiscard]]
    bool HasGoodPath() const override;

    [[nodiscard]]
    bool FollowingLeader() const override;

    void IgnoreFormation(bool ignore) override;

    [[nodiscard]]
    bool IsIgnoringFormation() const override;

    [[nodiscard]]
    bool AtGoal() const override;

    [[nodiscard]]
    bool CanPathTo(moho::math::Vector3f* outTargetPos, const SAiNavigatorGoal& goal) const override;

    void Func1() override;

    [[nodiscard]]
    SNavPath* GetNavPath() const override;

    [[nodiscard]]
    bool NavigatorMakeIdle() override;

    int Execute() override;

  private:
    void ApplyGoalAndStartPathing(const SAiNavigatorGoal& goal);

  public:
    static scfa::RType* sType;

    CAiPathNavigator* mPathNavigator;
    /**
     * What this navigator is chasing, if anything. Reflected as
     * `WeakPtr<Entity>` - a target seen only on radar is a `ReconBlip` rather
     * than a `Unit`.
     */
    WeakPtr<Entity> mDestinationEntity;
    SAiNavigatorGoal mGoal;
  };
} // namespace moho
