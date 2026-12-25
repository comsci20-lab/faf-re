// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/tasks/CUnitGetBuiltTask.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/task/CCommandTask.h"
#include "moho/unit/core/Unit.h"

namespace moho
{
  namespace
  {
    constexpr const char* kAiUnitCommandsPath = __FILE__;
  }

  /**
   * Tracks build completion for the owner unit and completes when the unit is
   * mobile and attached to a parent transporter/entity.
   */
  int CUnitGetBuiltTask::Execute()
  {
    if (mTaskState == TASKSTATE_Preparing) {
      if (mUnit->IsBeingBuilt()) {
        return 1;
      }

      if (!mUnit->IsMobile()) {
        return -1;
      }

      mTaskState = TASKSTATE_Waiting;
    } else if (mTaskState != TASKSTATE_Waiting) {
      scfa::HandleAssertFailure("invariant broken: Reached the supposably unreachable.", 557, kAiUnitCommandsPath);
    }

    return (mUnit->mAttachInfo.GetAttachTargetEntity() != nullptr) ? 1 : -1;
  }

  CUnitGetBuiltTask::CUnitGetBuiltTask()
    : CCommandTask()
  {}

  /**
   * Constructs one built-task child lane from parent command-dispatch context.
   */
  CUnitGetBuiltTask::CUnitGetBuiltTask(
    CCommandTask* const parent
  )
    : CCommandTask(parent)
  {}

  /**
   * Runs `CCommandTask` teardown for the built-task lane; there is no extra
   * derived state to release.
   */
  CUnitGetBuiltTask::~CUnitGetBuiltTask() = default;
} // namespace moho

namespace
{

} // namespace

namespace moho
{
  /**
   * Loads the `CCommandTask` base; the derived class adds no archived fields.
   * Inlined into `scfa::SerSaveLoadHelper<CUnitGetBuiltTask>::Deserialize`.
   */
  void CUnitGetBuiltTask::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  )
  {
    archive->Read(scfa::RTypeOf<moho::CCommandTask>(), static_cast<CCommandTask*>(this), ownerRef);
  }

  /**
   * Saves the `CCommandTask` base. Inlined into
   * `scfa::SerSaveLoadHelper<CUnitGetBuiltTask>::Serialize`.
   */
  void CUnitGetBuiltTask::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef& ownerRef
  ) const
  {
    archive->Write(scfa::RTypeOf<moho::CCommandTask>(), static_cast<const CCommandTask*>(this), ownerRef);
  }
} // namespace moho

namespace moho
{
  struct CUnitGetBuiltTaskSerializer : scfa::SerSaveLoadHelper<CUnitGetBuiltTask>
  {};
} // namespace moho

namespace
{
  moho::CUnitGetBuiltTaskSerializer gCUnitGetBuiltTaskSerializer;
} // namespace
