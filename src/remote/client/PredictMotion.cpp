// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "remote/client/PredictMotion.h"

#include "moho/entity/EntityId.h"
#include "moho/entity/SSTIEntityVariableData.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"

// Added in our engine implementation, server mode: see PredictMotion.h.

namespace scfa::remote::client
{
  bool IsArmyUnitId(
    const std::uint32_t id,
    const std::int32_t army
  ) noexcept
  {
    return army >= 0 && id < moho::ToRaw(moho::EEntityIdSentinel::FirstNonUnitFamily) &&
      ((id >> 20u) & 0xFFu) == static_cast<std::uint32_t>(army);
  }

  SPredictMotion PredictMotionOf(
    const moho::REntityBlueprint* const blueprint,
    const bool isUnit,
    const moho::SSTIEntityVariableData& data
  )
  {
    SPredictMotion motion;
    if (!isUnit || blueprint == nullptr) {
      return motion;
    }
    const auto& physics = static_cast<const moho::RUnitBlueprint*>(blueprint)->Physics;
    motion.maxSpeed = physics.MaxSpeed;
    motion.acceleration = physics.MaxAcceleration;
    motion.brake = physics.MaxBrake;
    motion.turnRateDegrees = physics.TurnRate;
    motion.groundFollow = physics.MotionType == moho::RULEUMT_Land || physics.MotionType == moho::RULEUMT_Biped;
    motion.leads = physics.MotionType != moho::RULEUMT_None && physics.MotionType != moho::RULEUMT_Air &&
      physics.MaxSpeed > 0.0f && data.mAttachmentParentRef == moho::ToRaw(moho::EEntityIdSentinel::Invalid) &&
      data.mIsBeingBuilt == 0u && data.mIsDead == 0u;
    return motion;
  }
} // namespace scfa::remote::client
