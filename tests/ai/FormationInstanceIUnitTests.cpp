// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "gtest/gtest.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <memory>

#include "lua/LuaObject.h"
#include "moho/ai/CAiFormationInstance.h"
#include "moho/command/SSTICommandIssueData.h"
#include "moho/render/camera/VTransform.h"
#include "moho/resource/RResId.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/sim/SOCellPos.h"
#include "moho/unit/core/IUnit.h"
#include "moho/unit/core/Unit.h"

namespace
{
  // Sits in front of the stub's IUnit part, as UserUnit's own members do, so the IUnit part is not at
  // offset 0 and the stub is not a Unit. The words are no valid pointer, so reading one as Unit's fails.
  struct PrimaryPadBase
  {
    virtual ~PrimaryPadBase() = default;
    std::array<std::uintptr_t, 32> poison{};

    PrimaryPadBase()
    {
      poison.fill(static_cast<std::uintptr_t>(0x3E9DB22Full));
    }
  };

  class NonZeroOffsetIUnitStub final : public PrimaryPadBase, public moho::IUnit
  {
  public:
    NonZeroOffsetIUnitStub(
      const moho::EntId entityId,
      const moho::RUnitBlueprint* const blueprint,
      LuaPlus::LuaState* const luaState,
      const Wm3::Vec3f& position,
      const bool mobile
    )
      : mEntityId(entityId)
      , mBlueprint(blueprint)
      , mLuaState(luaState)
      , mPosition(position)
      , mTransform(position, Wm3::Quatf(1.0f, 0.0f, 0.0f, 0.0f))
      , mMobile(mobile)
    {}

    moho::Unit const* IsUnit() const override
    {
      return nullptr;
    }
    moho::Unit* IsUnit() override
    {
      return nullptr;
    }
    moho::UserUnit const* IsUserUnit() const override
    {
      return nullptr;
    }
    moho::UserUnit* IsUserUnit() override
    {
      return nullptr;
    }
    moho::EntId GetEntityId() const override
    {
      return mEntityId;
    }
    Wm3::Vec3f const& GetPosition() const override
    {
      return mPosition;
    }
    moho::VTransform const& GetTransform() const override
    {
      return mTransform;
    }
    moho::RUnitBlueprint const* GetBlueprint() const override
    {
      return mBlueprint;
    }
    LuaPlus::LuaObject GetLuaObject() override
    {
      LuaPlus::LuaObject obj;
      obj.AssignNewTable(mLuaState, 0, 0);
      return obj;
    }
    float CalcTransportLoadFactor() const override
    {
      return 1.0f;
    }
    bool IsDead() const override
    {
      return mDead;
    }
    bool DestroyQueued() const override
    {
      return false;
    }
    bool IsMobile() const override
    {
      return mMobile;
    }
    bool IsBeingBuilt() const override
    {
      return false;
    }
    bool IsNavigatorIdle() const override
    {
      return true;
    }
    bool IsUnitState(
      moho::EUnitState
    ) const override
    {
      return false;
    }
    moho::UnitAttributes& GetAttributes() override
    {
      return mAttributes;
    }
    moho::UnitAttributes const& GetAttributes() const override
    {
      return mAttributes;
    }
    moho::StatItem* GetStat(
      gpg::StrArg,
      std::string const&
    ) override
    {
      return nullptr;
    }
    moho::StatItem* GetStat(
      gpg::StrArg,
      float const&
    ) override
    {
      return nullptr;
    }
    moho::StatItem* GetStat(
      gpg::StrArg,
      int const&
    ) override
    {
      return nullptr;
    }
    moho::StatItem* GetStat(
      gpg::StrArg
    ) override
    {
      return nullptr;
    }

    moho::EntId mEntityId{};
    const moho::RUnitBlueprint* mBlueprint{nullptr};
    LuaPlus::LuaState* mLuaState{nullptr};
    Wm3::Vec3f mPosition{};
    moho::VTransform mTransform{};
    moho::UnitAttributes mAttributes{};
    bool mMobile{true};
    bool mDead{false};
  };

  int DummyImport(
    lua_State* const L
  )
  {
    lua_newtable(L);
    return 1;
  }
} // namespace

TEST(
  FormationInstanceIUnitTests,
  DispatchesThroughIUnitWhenNotUnit
)
{
  LuaPlus::LuaState state{LuaPlus::LuaState::LIB_BASE};
  lua_register(state.GetCState(), "import", &DummyImport);

  moho::RUnitBlueprint groundBp(nullptr, moho::RResId{});
  groundBp.Physics.MotionType = moho::RULEUMT_Land;
  groundBp.mFootprint.mSizeX = 1;
  groundBp.mFootprint.mSizeZ = 1;

  moho::RUnitBlueprint airBp(nullptr, moho::RResId{});
  airBp.Physics.MotionType = moho::RULEUMT_Air;
  airBp.mFootprint.mSizeX = 2;
  airBp.mFootprint.mSizeZ = 2;

  NonZeroOffsetIUnitStub groundStub(
    static_cast<moho::EntId>(0x1001u), &groundBp, &state, Wm3::Vec3f{10.0f, 0.0f, 20.0f}, true
  );
  NonZeroOffsetIUnitStub airStub(
    static_cast<moho::EntId>(0x1002u), &airBp, &state, Wm3::Vec3f{14.0f, 5.0f, 22.0f}, true
  );

  moho::IUnit* const groundIUnit = &groundStub;
  moho::IUnit* const airIUnit = &airStub;
  ASSERT_NE(static_cast<const void*>(groundIUnit), static_cast<const void*>(&groundStub));

  std::unique_ptr<moho::CFormationInstance> formation(moho::CFormationInstance::Create(nullptr, &state, [] {
    gpg::fastvector_n<moho::WeakPtr<moho::IUnit>, 4> emptyUnits{};
    return emptyUnits;
  }(), "TestFormation", moho::SCoordsVec2{30.0f, 40.0f}, Wm3::Quatf(1.0f, 0.0f, 0.0f, 0.0f)));
  ASSERT_NE(formation, nullptr);
  formation->mCommandType = moho::EUnitCommandType::UNITCOMMAND_FormMove;

  EXPECT_EQ(formation->GetLayer(groundIUnit), 0);
  EXPECT_EQ(formation->GetLayer(airIUnit), 1);

  formation->AddUnit(groundIUnit);
  formation->AddUnit(airIUnit);
  EXPECT_EQ(formation->UnitCount(), 2);
  EXPECT_TRUE(formation->Contains(groundIUnit, true));
  EXPECT_TRUE(formation->Contains(airIUnit, true));

  formation->UpdateFormation();

  moho::SCoordsVec2 pos{};
  formation->GetFormationPosition(&pos, groundIUnit, nullptr);
  EXPECT_FLOAT_EQ(pos.x, groundStub.GetPosition().x);
  EXPECT_FLOAT_EQ(pos.z, groundStub.GetPosition().z);

  moho::SOCellPos cell{};
  formation->GetAdjustedFormationPosition(&cell, groundIUnit, nullptr);

  moho::SCoordsVec2 offsetPos{};
  formation->GetOffsetPosition(&offsetPos, groundIUnit, nullptr);

  Wm3::Vec3f targetPos{};
  formation->GetTargetPosition(&targetPos, groundIUnit, nullptr);

  Wm3::Vec3f forwardVec{};
  formation->GetForwardVector(&forwardVec, groundIUnit);

  EXPECT_TRUE(formation->IsInFormation(groundIUnit));
  EXPECT_EQ(formation->GetPriority(groundIUnit, nullptr), 1);
  EXPECT_EQ(formation->GetLeader(groundIUnit, nullptr), nullptr);

  float speedScale = 0.0f;
  EXPECT_FLOAT_EQ(formation->CalcFormationSpeed(groundIUnit, &speedScale, nullptr), 0.0f);

  groundStub.mDead = true;
  EXPECT_TRUE(formation->RemoveDeadUnits(airIUnit));
  EXPECT_EQ(formation->UnitCount(), 1);

  formation->RemoveUnit(airIUnit);
  EXPECT_EQ(formation->UnitCount(), 0);
}

// Dragging to turn a formation preview calls SetOrientation every frame (CFormation::UpdateOrientation),
// and the next GetFormationPosition from the preview drawing rebuilds the plan from the UI's units.
TEST(
  FormationInstanceIUnitTests,
  RebuildsAfterTurnAndScaleWhenNotUnit
)
{
  LuaPlus::LuaState state{LuaPlus::LuaState::LIB_BASE};
  lua_register(state.GetCState(), "import", &DummyImport);

  moho::RUnitBlueprint groundBp(nullptr, moho::RResId{});
  groundBp.Physics.MotionType = moho::RULEUMT_Land;
  groundBp.mFootprint.mSizeX = 1;
  groundBp.mFootprint.mSizeZ = 1;

  NonZeroOffsetIUnitStub first(
    static_cast<moho::EntId>(0x2001u), &groundBp, &state, Wm3::Vec3f{10.0f, 0.0f, 20.0f}, true
  );
  NonZeroOffsetIUnitStub second(
    static_cast<moho::EntId>(0x2002u), &groundBp, &state, Wm3::Vec3f{12.0f, 0.0f, 20.0f}, true
  );

  gpg::fastvector_n<moho::WeakPtr<moho::IUnit>, 4> units{};
  units.push_back(moho::WeakPtr<moho::IUnit>(&first));
  units.push_back(moho::WeakPtr<moho::IUnit>(&second));
  std::unique_ptr<moho::IFormationInstance> formation(
    moho::CFormationInstance::Create(
      nullptr, &state, units, "TestFormation", moho::SCoordsVec2{30.0f, 40.0f}, Wm3::Quatf(1.0f, 0.0f, 0.0f, 0.0f)
    )
  );
  ASSERT_NE(formation, nullptr);
  EXPECT_EQ(formation->UnitCount(), 2);

  moho::SCoordsVec2 pos{};
  for (int frame = 0; frame < 4; ++frame) {
    const float angle = 0.3f * static_cast<float>(frame + 1);
    formation->SetOrientation(Wm3::Quatf(std::cos(angle), 0.0f, std::sin(angle), 0.0f));
    formation->SetScale(1.0f + 0.25f * static_cast<float>(frame));
    EXPECT_TRUE(formation->Contains(&first, true));
    formation->GetFormationPosition(&pos, &first, nullptr);
    formation->GetFormationPosition(&pos, &second, nullptr);
  }
  EXPECT_EQ(formation->UnitCount(), 2);

  // A unit that dies during the drag is dropped by the next rebuild.
  second.mDead = true;
  formation->SetOrientation(Wm3::Quatf(1.0f, 0.0f, 0.0f, 0.0f));
  formation->GetFormationPosition(&pos, &first, nullptr);
  EXPECT_EQ(formation->UnitCount(), 1);
  EXPECT_FALSE(formation->Contains(&second, true));
}
