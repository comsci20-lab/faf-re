// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SimDebugCommandRegistrations.h"

#include "moho/console/CConAlias.h"
#include "moho/sim/CSimConFunc.h"
#include "moho/sim/CSimConVarBase.h"
#include "moho/sim/Sim.h"

namespace
{
  moho::TConVar<bool> gTConVar_ren_Steering(
    "ren_Steering",
    "Draws each unit's steering path and collision lines. A unit whose steering sleeps (sim_SteeringSleep) draws none "
    "until it is woken; sim_TaskSleep 0 brings them all back.",
    &moho::ren_Steering
  );
} // namespace

namespace moho
{
  moho::CConAlias
    gConAlias_sim_TestVarBool("sim_TestVarBool", "Test variable - not used.", "DoSimCommand sim_TestVarBool");

  TSimConVar<bool> gSimConVar_sim_TestVarBool(false, "sim_TestVarBool", false);

  moho::CConAlias gConAlias_sim_TestVar("sim_TestVar", "Test variable - not used.", "DoSimCommand sim_TestVar");

  TSimConVar<int> gSimConVar_sim_TestVar(false, "sim_TestVar", 0);

  moho::CConAlias
    gConAlias_sim_TestVarUByte("sim_TestVarUByte", "Test variable - not used.", "DoSimCommand sim_TestVarUByte");

  TSimConVar<std::uint8_t> gSimConVar_sim_TestVarUByte(false, "sim_TestVarUByte", 0);

  moho::CConAlias
    gConAlias_sim_TestVarFloat("sim_TestVarFloat", "Test variable - not used.", "DoSimCommand sim_TestVarFloat");

  TSimConVar<float> gSimConVar_sim_TestVarFloat(false, "sim_TestVarFloat", 0.0f);

  moho::CConAlias
    gConAlias_sim_TestVarStr("sim_TestVarStr", "Test variable - not used.", "DoSimCommand sim_TestVarStr");

  TSimConVar<fa::string> gSimConVar_sim_TestVarStr(false, "sim_TestVarStr", fa::string("yea!"));

  moho::CConAlias gConAlias_sim_TestFunc("sim_TestFunc", "Test function; never used", "DoSimCommand sim_TestFunc");

  CSimConFunc gSimConFunc_sim_TestFunc(false, "sim_TestFunc", &Sim::sim_TestFunc);

  moho::CConAlias gConAlias_SimLog("SimLog", "Log a string (for debugging purposes)", "DoSimCommand SimLog");

  CSimConFunc gSimConFunc_SimLog(false, "SimLog", &Sim::Log);

  moho::CConAlias gConAlias_SimWarn("SimWarn", "Log a warning string (for debugging purposes)", "DoSimCommand SimWarn");

  CSimConFunc gSimConFunc_SimWarn(false, "SimWarn", &Sim::SimWarn);

  moho::CConAlias
    gConAlias_SimError("SimError", "Log an error string (for debugging purposes)", "DoSimCommand SimError");

  CSimConFunc gSimConFunc_SimError(false, "SimError", &Sim::SimError);

  moho::CConAlias
    gConAlias_SimAssert("SimAssert", "Fail an assertion (for debugging purposes)", "DoSimCommand SimAssert");

  CSimConFunc gSimConFunc_SimAssert(false, "SimAssert", &Sim::SimAssert);

  moho::CConAlias gConAlias_SimCrash("SimCrash", "Cause a crash (for debugging purposes)", "DoSimCommand SimCrash");

  CSimConFunc gSimConFunc_SimCrash(false, "SimCrash", &Sim::SimCrash);

  moho::CConAlias gConAlias_path_BackgroundUpdate(
    "path_BackgroundUpdate",
    "Update pathfinding tables in background",
    "DoSimCommand path_BackgroundUpdate"
  );

  TSimConVar<bool> gSimConVar_path_BackgroundUpdate(false, "path_BackgroundUpdate", true);

  moho::CConAlias gConAlias_path_BackgroundBudget(
    "path_BackgroundBudget",
    "Maximum number of steps to run pathfinder in background",
    "DoSimCommand path_BackgroundBudget"
  );

  TSimConVar<int> gSimConVar_path_BackgroundBudget(false, "path_BackgroundBudget", 1000);

  moho::CConAlias gConAlias_sim_ChecksumPeriod(
    "sim_ChecksumPeriod",
    "How many beats between checksums.",
    "DoSimCommand sim_ChecksumPeriod"
  );

  TSimConVar<int> gSimConVar_sim_ChecksumPeriod(false, "sim_ChecksumPeriod", 50);

  moho::CConAlias gConAlias_sim_DebugCrash("sim_DebugCrash", "Crash the sim.", "DoSimCommand sim_DebugCrash");

  CSimConFunc gSimConFunc_sim_DebugCrash(false, "sim_DebugCrash", &Sim::sim_DebugCrash);

  moho::CConAlias gConAlias_SimLua("SimLua", "Run some lua code in the sim's Lua.", "DoSimCommand SimLua");

  CSimConFunc gSimConFunc_SimLua(false, "SimLua", &Sim::SimLua);

  moho::CConAlias gConAlias_DebugMoveCamera(
    "DebugMoveCamera",
    "Debug function for moving the camera in sim script.",
    "DoSimCommand DebugMoveCamera"
  );

  CSimConFunc gSimConFunc_DebugMoveCamera(false, "DebugMoveCamera", &Sim::DebugMoveCamera);

  moho::CConAlias gConAlias_path_TimeoutPreview(
    "path_TimeoutPreview",
    "Maximum number of ticks to allow pathfinder preview to take",
    "DoSimCommand path_TimeoutPreview"
  );

  TSimConVar<int> gSimConVar_path_TimeoutPreview(false, "path_TimeoutPreview", 1000);

  moho::CConAlias gConAlias_path_GeneratePreview(
    "path_GeneratePreview",
    "Do a pathfind for the UI preview",
    "DoSimCommand path_GeneratePreview"
  );

  CSimConFunc gSimConFunc_path_GeneratePreview(true, "path_GeneratePreview", &Sim::path_GeneratePreview);

  moho::CConAlias gConAlias_dbg("dbg", "Enable/Disable debug overlay", "DoSimCommand dbg");

  CSimConFunc gSimConFunc_dbg(false, "dbg", &Sim::dbg);

  moho::CConAlias gConAlias_SallyShears("SallyShears", "Reveal entire map.", "DoSimCommand SallyShears");

  CSimConFunc gSimConFunc_SallyShears(false, "SallyShears", &Sim::SallyShears);

  moho::CConAlias gConAlias_BlingBling("BlingBling", "Cash money yo", "DoSimCommand BlingBling");

  CSimConFunc gSimConFunc_BlingBling(false, "BlingBling", &Sim::BlingBling);

  moho::CConAlias gConAlias_ZeroExtraStorage(
    "ZeroExtraStorage",
    "Set energy and mass extra storage to 0",
    "DoSimCommand ZeroExtraStorage"
  );

  CSimConFunc gSimConFunc_ZeroExtraStorage(false, "ZeroExtraStorage", &Sim::ZeroExtraStorage);

  moho::CConAlias
    gConAlias_DamageUnit("DamageUnit", "Damage the selected unit (negative values heal)", "DoSimCommand DamageUnit");

  CSimConFunc gSimConFunc_DamageUnit(false, "DamageUnit", &Sim::DamageUnit);

  moho::CConAlias gConAlias_AddImpulse("AddImpulse", "AddImpulse (x,y,z)", "DoSimCommand AddImpulse");

  CSimConFunc gSimConFunc_AddImpulse(false, "AddImpulse", &Sim::AddImpulse);

  moho::CConAlias gConAlias_NeedRefuelThresholdRatio(
    "NeedRefuelThresholdRatio",
    "Start looking for refueling platform when fuel ratio drops below this point",
    "DoSimCommand NeedRefuelThresholdRatio"
  );

  TSimConVar<float> gSimConVar_NeedRefuelThresholdRatio(false, "NeedRefuelThresholdRatio", 0.2f);

  moho::CConAlias gConAlias_NeedRepairThresholdRatio(
    "NeedRepairThresholdRatio",
    "Start looking for refueling platform when health ratio drops below this point",
    "DoSimCommand NeedRepairThresholdRatio"
  );

  TSimConVar<float> gSimConVar_NeedRepairThresholdRatio(false, "NeedRepairThresholdRatio", 0.75f);

  moho::CConAlias gConAlias_NoDamage("NoDamage", "Disables all damage to units when set.", "DoSimCommand NoDamage");

  TSimConVar<bool> gSimConVar_NoDamage(false, "NoDamage", false);

  moho::CConAlias
    gConAlias_AI_RunOpponentAI("AI_RunOpponentAI", "Turns on or off Opponent AI", "DoSimCommand AI_RunOpponentAI");

  TSimConVar<bool> gSimConVar_AI_RunOpponentAI(true, "AI_RunOpponentAI", true);

  moho::CConAlias gConAlias_AI_DebugArmyIndex(
    "AI_DebugArmyIndex",
    "Set up a army index for debugging purposes",
    "DoSimCommand AI_DebugArmyIndex"
  );

  TSimConVar<int> gSimConVar_AI_DebugArmyIndex(true, "AI_DebugArmyIndex", -1);

  moho::CConAlias gConAlias_AI_RenderDebugAttackVectors(
    "AI_RenderDebugAttackVectors",
    "Toggle on/off rendering of debug base attack vectors",
    "DoSimCommand AI_RenderDebugAttackVectors"
  );

  TSimConVar<bool> gSimConVar_AI_RenderDebugAttackVectors(true, "AI_RenderDebugAttackVectors", false);

  moho::CConAlias gConAlias_AI_RenderDebugPlayableRect(
    "AI_RenderDebugPlayableRect",
    "Toggle on/off rendering of debug playable rect",
    "DoSimCommand AI_RenderDebugPlayableRect"
  );

  TSimConVar<bool> gSimConVar_AI_RenderDebugPlayableRect(true, "AI_RenderDebugPlayableRect", false);

  moho::CConAlias gConAlias_AI_DebugCollision(
    "AI_DebugCollision",
    "Toggle on/off collision detection",
    "DoSimCommand AI_DebugCollision"
  );

  TSimConVar<bool> gSimConVar_AI_DebugCollision(false, "AI_DebugCollision", false);

  moho::CConAlias gConAlias_AI_DebugIgnorePlayableRect(
    "AI_DebugIgnorePlayableRect",
    "Toggle on/off ignore playable rect",
    "DoSimCommand AI_DebugIgnorePlayableRect"
  );

  TSimConVar<bool> gSimConVar_AI_DebugIgnorePlayableRect(false, "AI_DebugIgnorePlayableRect", false);

  moho::CConAlias gConAlias_ai_InstaBuild("ai_InstaBuild", "Units build instantly.", "DoSimCommand ai_InstaBuild");

  TSimConVar<bool> gSimConVar_ai_InstaBuild(false, "ai_InstaBuild", false);

  moho::CConAlias gConAlias_ai_FreeBuild("ai_FreeBuild", "Unit build costs are 0", "DoSimCommand ai_FreeBuild");

  TSimConVar<bool> gSimConVar_ai_FreeBuild(false, "ai_FreeBuild", false);

  moho::CConAlias gConAlias_ai_SteeringAirTolerance(
    "ai_SteeringAirTolerance",
    "Tolerance used to detect whether an aircraft has reached its destination.",
    "DoSimCommand ai_SteeringAirTolerance"
  );

  TSimConVar<float> gSimConVar_ai_SteeringAirTolerance(false, "ai_SteeringAirTolerance", 4.0f);

  moho::CConAlias gConAlias_WeaponTerrainBlockageTest(
    "WeaponTerrainBlockageTest",
    "Toggle on/off wepaon collision tests against terrain blockages",
    "DoSimCommand WeaponTerrainBlockageTest"
  );

  TSimConVar<bool> gSimConVar_WeaponTerrainBlockageTest(false, "WeaponTerrainBlockageTest", true);

  moho::CConAlias gConAlias_DebugAIStatesOff(
    "DebugAIStatesOff",
    "debug function to show some AI states",
    "DoSimCommand DebugAIStatesOff"
  );

  CSimConFunc gSimConFunc_DebugAIStatesOff(false, "DebugAIStatesOff", &Sim::DebugAIStatesOff);

  moho::CConAlias gConAlias_DebugAIStatesOn(
    "DebugAIStatesOn",
    "debug function to show some AI states",
    "DoSimCommand DebugAIStatesOn"
  );

  CSimConFunc gSimConFunc_DebugAIStatesOn(false, "DebugAIStatesOn", &Sim::DebugAIStatesOn);

  moho::CConAlias
    gConAlias_TrackStats("TrackStats", "Begin/End tracking stats of selected units.", "DoSimCommand TrackStats");

  CSimConFunc gSimConFunc_TrackStats(false, "TrackStats", &Sim::TrackStats);

  moho::CConAlias gConAlias_DumpUnits("DumpUnits", "Print out units in play", "DoSimCommand DumpUnits");

  CSimConFunc gSimConFunc_DumpUnits(false, "DumpUnits", &Sim::DumpUnits);

  moho::CConAlias gConAlias_DebugSetPlayableRect(
    "DebugSetPlayableRect",
    "Set the playable rect of the map (minX, minZ, maxX, maxZ).",
    "DoSimCommand DebugSetPlayableRect"
  );

  CSimConFunc gSimConFunc_DebugSetPlayableRect(false, "DebugSetPlayableRect", &Sim::DebugSetPlayableRect);

  moho::CConAlias gConAlias_DebugDumpArmyStats(
    "DebugDumpArmyStats",
    "Dump current stats for army index.",
    "DoSimCommand DebugDumpArmyStats"
  );

  CSimConFunc gSimConFunc_DebugDumpArmyStats(false, "DebugDumpArmyStats", &Sim::DebugDumpArmyStats);

  moho::CConAlias gConAlias_DebugSetProductionInActive(
    "DebugSetProductionInActive",
    "debug function to turn selected units production of resources into inactive state",
    "DoSimCommand DebugSetProductionInActive"
  );

  CSimConFunc
    gSimConFunc_DebugSetProductionInActive(false, "DebugSetProductionInActive", &Sim::DebugSetProductionInActive);

  moho::CConAlias gConAlias_DebugSetProductionActive(
    "DebugSetProductionActive",
    "debug function to turn selected units production of resources into active state",
    "DoSimCommand DebugSetProductionActive"
  );

  CSimConFunc gSimConFunc_DebugSetProductionActive(false, "DebugSetProductionActive", &Sim::DebugSetProductionActive);

  moho::CConAlias gConAlias_DebugSetConsumptionInActive(
    "DebugSetConsumptionInActive",
    "debug function to turn selected units consumption of resources into inactive state",
    "DoSimCommand DebugSetConsumptionInActive"
  );

  CSimConFunc
    gSimConFunc_DebugSetConsumptionInActive(false, "DebugSetConsumptionInActive", &Sim::DebugSetConsumptionInActive);

  moho::CConAlias gConAlias_DebugSetConsumptionActive(
    "DebugSetConsumptionActive",
    "debug function to turn selected units consumption of resources into active state",
    "DoSimCommand DebugSetConsumptionActive"
  );

  CSimConFunc
    gSimConFunc_DebugSetConsumptionActive(false, "DebugSetConsumptionActive", &Sim::DebugSetConsumptionActive);

  moho::CConAlias gConAlias_Purge(
    "Purge",
    "Purge all entities of a specified type <shield|projectile|unit|all>.  If any optional army indices are supplied, "
    "destroy those army's entities.",
    "DoSimCommand Purge"
  );

  CSimConFunc gSimConFunc_Purge(false, "Purge", &Sim::Purge);

  moho::CConAlias gConAlias_KillAll("KillAll", "Kill all units", "DoSimCommand KillAll");

  CSimConFunc gSimConFunc_KillAll(false, "KillAll", &Sim::KillAll);

  moho::CConAlias gConAlias_DestroyAll(
    "DestroyAll",
    "Destroy all units.  If any optional army indices are supplied, destroy those army's units.",
    "DoSimCommand DestroyAll"
  );

  CSimConFunc gSimConFunc_DestroyAll(false, "DestroyAll", &Sim::DestroyAll);

} // namespace moho
