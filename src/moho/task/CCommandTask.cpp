// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CCommandTask.h"

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <new>
#include <string>
#include <stdexcept>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"
#include "moho/misc/StatItem.h"
#include "moho/sim/Sim.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

using namespace moho;

namespace
{

  bool gCCommandTaskTypeInfoPreregistered = false;

  [[nodiscard]] CCommandTaskTypeInfo* AcquireCCommandTaskTypeInfo()
  {
    static CCommandTaskTypeInfo sInstance;
    if (!gCCommandTaskTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(CCommandTask), &sInstance);
      gCCommandTaskTypeInfoPreregistered = true;
    }

    return &sInstance;
  }

  scfa::RRef MakeEAiResultRef(
    EAiResult* const value
  )
  {
    scfa::RRef out{};
    out.mObj = value;
    out.mType = scfa::RTypeOf<EAiResult>();
    return out;
  }

  template <class TObject>
  TObject* ReadTypedPointer(
    scfa::ReadArchive* const archive,
    const scfa::RRef& ownerRef,
    scfa::RType* const expectedType,
    const char* const expectedName
  )
  {
    scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    if (tracked.type == expectedType) {
      return static_cast<TObject*>(tracked.object);
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;

    if (expectedType != nullptr && tracked.type != nullptr) {
      const scfa::RRef upcast = scfa::REF_UpcastPtr(source, expectedType);
      if (upcast.mObj) {
        return static_cast<TObject*>(upcast.mObj);
      }
    }

    const char* const expectedTypeName = expectedType ? expectedType->GetName() : expectedName;
    const char* const actualTypeName = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expectedTypeName ? expectedTypeName : expectedName,
      actualTypeName ? actualTypeName : "null"
    );
    throw std::runtime_error(msg.c_str());
  }

  /**
   * Constructs and preregisters static RTTI descriptor storage for `CCommandTask`.
   */
  scfa::RType* construct_CCommandTaskTypeInfo()
  {
    return AcquireCCommandTaskTypeInfo();
  }

} // namespace

scfa::RType* CCommandTask::sType = nullptr;

/**
 * Base teardown only: `InstanceCounter<CCommandTask>`'s -1, then `CTask`.
 */
CCommandTask::~CCommandTask() {}

int CCommandTask::Execute()
{
  // Reaching here means a subclass did not install its own vtable -- which is
  // what happened to the attack tasks while they carried `CCommandTask` as raw
  // storage instead of a real base, and it aborted the sim thread with no clue
  // as to which task was at fault. Name the object before going down.
  scfa::Warnf(
    "CCommandTask::Execute reached on '%s': that vtable slot is pure in the "
    "binary, so this task type never installed its own Execute.",
    typeid(*this).name()
  );
  std::terminate();
}

/**
 * Initializes a detached command task with explicit unit/sim context.
 */
CCommandTask::CCommandTask(
  Unit* const unit,
  Sim* const sim
)
  : CTask(nullptr, false)
  , mUnit(unit)
  , mSim(sim)
  , mTaskState(TASKSTATE_Preparing)
  , mDispatchResult(nullptr)
  , mLinkResult(static_cast<EAiResult>(0))
{}

/**
 * Initializes a detached command task with null context.
 */
CCommandTask::CCommandTask()
  : CTask(nullptr, false)
  , mUnit(nullptr)
  , mSim(nullptr)
  , mTaskState(TASKSTATE_Preparing)
  , mDispatchResult(nullptr)
  , mLinkResult(static_cast<EAiResult>(0))
{}

/**
 * Initializes one child command task from `parent` task context, inheriting
 * task-thread/unit/sim lanes and chaining dispatch-result storage.
 */
CCommandTask::CCommandTask(
  CCommandTask* const parent
)
  : CTask(parent ? parent->mOwnerThread : nullptr, parent != nullptr && parent->mOwnerThread != nullptr)
  , mUnit(parent ? parent->mUnit : nullptr)
  , mSim(parent ? parent->mSim : nullptr)
  , mTaskState(TASKSTATE_Preparing)
  , mDispatchResult(parent ? &parent->mLinkResult : nullptr)
  , mLinkResult(static_cast<EAiResult>(0))
{

  if (parent) {
    parent->mLinkResult = static_cast<EAiResult>(0);
  }
}

/**
 * Returns the bound command-task unit lane pointer.
 */
Unit* CCommandTask::GetUnit() const noexcept
{
  return mUnit;
}

CCommandTaskTypeInfo::~CCommandTaskTypeInfo() = default;

const char* CCommandTaskTypeInfo::GetName() const
{
  return "CCommandTask";
}

void CCommandTaskTypeInfo::Init()
{
  size_ = sizeof(CCommandTask);
  scfa::RType::Init();
  AddBase_CTask(this);
  Finish();
}

/**
 * Registers `CTask` as the primary base at offset 0.
 */
void CCommandTaskTypeInfo::AddBase_CTask(
  scfa::RType* const typeInfo
)
{
  scfa::AddReflectedBase<CTask>(typeInfo);
}

namespace scfa
{
  /**
   * Builds one typed reflection reference for `moho::CCommandTask*`,
   * preserving dynamic-derived ownership and base-offset adjustment.
   */
  scfa::RRef* RRef_CCommandTask(
    scfa::RRef* const outRef,
    moho::CCommandTask* const value
  )
  {
    return scfa::WriteDerivedRef(outRef, value);
  }
} // namespace scfa

namespace moho
{
  /**
   * Ensures the `CCommandTask` RTTI descriptor is constructed and
   * preregistered.
   */
  void register_CCommandTaskTypeInfo()
  {
    (void)construct_CCommandTaskTypeInfo();
  }
} // namespace moho

namespace
{
  struct CCommandTaskReflectionBootstrap
  {
    CCommandTaskReflectionBootstrap()
    {
      moho::register_CCommandTaskTypeInfo();
    }
  };

  CCommandTaskReflectionBootstrap gCCommandTaskReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CCommandTaskTypeInfo_7e4818,
  moho::register_CCommandTaskTypeInfo
)

SCFA_PREREGISTER_INIT(
  AcquireCCommandTaskTypeInfo_7e4818,
  AcquireCCommandTaskTypeInfo
)

namespace moho
{
  void CCommandTask::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int,
    const scfa::RRef&
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->TrackPointer(MakeEAiResultRef(&mLinkResult));

    scfa::RType* taskType = CTask::sType;
    if (!taskType) {
      taskType = scfa::RTypeOf<CTask>();
      CTask::sType = taskType;
    }
    archive->Read(taskType, static_cast<CTask*>(this), owner);

    mUnit = ReadTypedPointer<Unit>(archive, owner, scfa::RTypeOf<Unit>(), "Unit");
    mSim = ReadTypedPointer<Sim>(archive, owner, scfa::RTypeOf<Sim>(), "Sim");

    int taskState = 0;
    archive->ReadInt(&taskState);
    mTaskState = static_cast<ETaskState>(taskState);

    scfa::RType* aiResultType = scfa::RTypeOf<EAiResult>();
    archive->Read(aiResultType, &mLinkResult, owner);
    mDispatchResult = ReadTypedPointer<EAiResult>(archive, owner, aiResultType, "EAiResult");
  }

  void CCommandTask::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int,
    const scfa::RRef&
  )
  {
    SCFA_ASSERT(archive != nullptr);
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->PreCreatedPtr(MakeEAiResultRef(&mLinkResult));

    scfa::RType* taskType = CTask::sType;
    if (!taskType) {
      taskType = scfa::RTypeOf<CTask>();
      CTask::sType = taskType;
    }
    archive->Write(taskType, static_cast<const CTask*>(this), owner);

    scfa::WriteRawPointer(
      archive, scfa::MakeDerivedRef(mUnit, scfa::RTypeOf<Unit>()), scfa::TrackedPointerState::Unowned, owner
    );
    scfa::WriteRawPointer(
      archive, scfa::MakeDerivedRef(mSim, scfa::RTypeOf<Sim>()), scfa::TrackedPointerState::Unowned, owner
    );
    archive->WriteInt(static_cast<int>(mTaskState));

    scfa::RType* const aiResultType = scfa::RTypeOf<EAiResult>();
    archive->Write(aiResultType, &mLinkResult, owner);
    scfa::WriteRawPointer(archive, MakeEAiResultRef(mDispatchResult), scfa::TrackedPointerState::Unowned, owner);
  }
} // namespace moho

namespace moho
{
  struct CCommandTaskSerializer : scfa::SerSaveLoadHelper<CCommandTask>
  {};
} // namespace moho

namespace
{
  moho::CCommandTaskSerializer gCCommandTaskSerializer;
} // namespace
