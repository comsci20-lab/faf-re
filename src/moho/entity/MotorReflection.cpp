// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/MotorReflection.h"

#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  moho::MotorSerializer gMotorSerializer;

  [[nodiscard]] moho::MotorTypeInfo& GetMotorTypeInfo()
  {
    static moho::MotorTypeInfo sInstance;
    return sInstance;
  }

} // namespace

namespace moho
{
  scfa::RType* Motor::sType = nullptr;

  MotorTypeInfo::MotorTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(Motor), this);
  }

  /**
   * Releases reflected base/field vectors through the `scfa::RType` base.
   */
  MotorTypeInfo::~MotorTypeInfo() = default;

  const char* MotorTypeInfo::GetName() const
  {
    return "Motor";
  }

  void MotorTypeInfo::Init()
  {
    size_ = sizeof(Motor);
    scfa::RType::Init();
    Finish();
  }

  void register_MotorTypeInfo()
  {
    (void)GetMotorTypeInfo();
  }

  /**
   * Forces this translation unit's global `MotorSerializer` instance to link into the reflection bootstrap sequence.
   */
  void register_MotorSerializer()
  {
    (void)gMotorSerializer;
  }
} // namespace moho

namespace
{
  struct MotorReflectionBootstrap
  {
    MotorReflectionBootstrap()
    {
      moho::register_MotorTypeInfo();
      moho::register_MotorSerializer();
    }
  };

  [[maybe_unused]] MotorReflectionBootstrap gMotorReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_MotorTypeInfo_5e60b9,
  moho::register_MotorTypeInfo
)
