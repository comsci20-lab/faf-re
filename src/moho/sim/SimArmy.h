// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "IArmy.h"

namespace moho
{
  class SimArmy : public IArmy
  {
  public:
    static scfa::RType* sType;
    static scfa::RType* sPointerType;
    [[nodiscard]] static scfa::RType* StaticGetClass();

    /**
     * Constructs the `IArmy` base subobject and installs the
     * `SimArmy` vtable on the complete object.
     */
    SimArmy();

    /**
     * Lazily resolves and caches reflected RTTI for `SimArmy*`.
     */
    [[nodiscard]] static scfa::RType* GetPointerType();

    /**
     * Deserializes the `IArmy` base-subobject through reflected RTTI.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes the `IArmy` base-subobject through reflected RTTI.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Restores the SimArmy vtable and tears down the IArmy subobject.
     */
    virtual ~SimArmy();

    // The army interface. SimArmy introduces this vtable; IArmy is a
    // non-polymorphic data base (see IArmy.h).

    virtual Sim* GetSim() = 0;
    virtual bool IsHuman() = 0;
    virtual const char* GetArmyType() = 0;
    virtual void SetArmyPlans(const fa::string& armyPlans) = 0;
    virtual const char* GetArmyPlans() = 0;
    virtual CInfluenceMap* GetIGrid() = 0;
    virtual CAiBrain* GetArmyBrain() = 0;
    virtual CAiReconDBImpl* GetReconDB() = 0;
    virtual CEconomy* GetEconomy() = 0;
    virtual void GenerateArmyStart() = 0;
    virtual void SetArmyStart(const moho::math::Vector2f& startPosition) = 0;
    virtual void GetArmyStartPos(moho::math::Vector2f& outStartPosition) = 0;
    virtual void SetAlliance(std::uint32_t armyId, int relationIndex) = 0;
    virtual void OnCommandSourceTerminated(std::uint32_t sourceId) = 0;
    virtual void OnTick() = 0;
    virtual SSTIArmyConstantData* CopyArmyConstantData(SSTIArmyConstantData* outBuffer) = 0;
    virtual SSTIArmyVariableData* CopyArmyVariableData(SSTIArmyVariableData* outBuffer) = 0;
    virtual CArmyStats* GetArmyStats() = 0;
    virtual float GetArmyUnitCostTotal() = 0;
    virtual void* GetPathFinder() = 0;
    virtual std::shared_ptr<void>* SetUnknownSharedRef(std::shared_ptr<void>* value) = 0;
    virtual std::shared_ptr<void>* GetUnknownSharedRef(std::shared_ptr<void>* outValue) = 0;
    virtual void SetPathPreview(const SArmyPathPreview& preview) = 0;
    virtual void GetPlatoonsList(ArmyPool& outPool) = 0;
    virtual CPlatoon* MakePlatoon(const char* platoonName, const char* aiPlan) = 0;
    virtual CPlatoon* GetPlatoonByName(const char* platoonName) = 0;
    virtual CPlatoon* GetPlatoonFor(Unit* unit, ESquadClass* outSquadClass) = 0;
    virtual void DisbandPlatoonUniquelyNamed(const char* platoonName) = 0;
    virtual void DisbandPlatoon(CPlatoon* platoon) = 0;
    /**
     * Clears the incoming unit set out of any current platoons, then assigns
     * those units into the named platoon's unassigned squad lane.
     */
    virtual void AssignUnitsToPlatoon(const EntitySetTemplate<Unit>* units, const char* platoonName) = 0;
    virtual void RemoveFromPlatoon(Unit* unit) = 0;
    virtual void RemoveUnitsFromPlatoons(const EntitySetTemplate<Unit>* units) = 0;
    virtual int GetNumPlatoonsTemplateNamed(const char* templateName) = 0;
    virtual int GetNumPlatoonWithPlan(const char* planName) = 0;
    virtual int CountUnitsInBoundsXZ(
      const moho::math::Vector3f& minBounds,
      const moho::math::Vector3f& maxBounds,
      const EntitySetTemplate<Unit>& unitSet
    ) = 0;
    virtual void UpdateAIDebugPlatoonStats(Unit* unit) = 0;
    virtual void AddUnitToCategorySet(Unit* unit) = 0;
    virtual bool ConsumeUnitFromCategorySet(Unit* unit) = 0;
    virtual void* GetUnits(void* outUnits, void* filterBuckets) = 0;
    virtual fa::vector<CArmyImpl*>* GetAlliedArmies(fa::vector<CArmyImpl*>* outArmyList) = 0;
    virtual float GetUnitCap() = 0;
    virtual void SetUnitCap(float unitCap) = 0;
    virtual bool IgnoreUnitCap() = 0;
    virtual void SetUseUnitCap(bool useUnitCap) = 0;
    virtual void SetIgnorePlayableRect(bool ignorePlayableRect) = 0;
    virtual bool UseWholeMap() = 0;
    virtual void AddBuildRestriction(void* restriction) = 0;
    virtual void RemoveBuildRestriction(void* restriction) = 0;
    virtual void SetNoRushTimer(float seconds) = 0;
    virtual void SetNoRushRadius(float radius) = 0;
    virtual void SetNoRushOffset(float offsetX, float offsetY) = 0;
    virtual std::int32_t GetPathcapLand() = 0;
    virtual std::int32_t GetPathcapSea() = 0;
    virtual std::int32_t GetPathcapBoth() = 0;
  };

  // vfptr, four bytes of alignment padding, then the 8-byte-aligned
  // IArmy payload. Together with alignof(IArmy) == 8 this pins
  // the base, which is what every IArmy accessor call site assumes.
} // namespace moho
