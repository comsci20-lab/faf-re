// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/task/CTaskThreadWeakPtrReflection.h"

#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "moho/task/CTaskThread.h"

namespace
{

  [[nodiscard]] scfa::RRef MakeCTaskThreadRef(
    moho::CTaskThread* thread
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = scfa::RTypeOf<moho::CTaskThread>();
    if (!thread) {
      return out;
    }

    scfa::RType* dynamicType = scfa::RTypeOf<moho::CTaskThread>();
    try {
      dynamicType = scfa::LookupRType(typeid(*thread));
    } catch (...) {
      dynamicType = scfa::RTypeOf<moho::CTaskThread>();
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType->IsDerivedFrom(scfa::RTypeOf<moho::CTaskThread>(), &baseOffset);
    SCFA_ASSERT(isDerived);
    if (!isDerived) {
      out.mObj = thread;
      out.mType = dynamicType;
      return out;
    }

    out.mObj = scfa::CompleteObject(thread, baseOffset);
    out.mType = dynamicType;
    return out;
  }

  [[nodiscard]] moho::CTaskThread* ReadPointerCTaskThread(
    scfa::ReadArchive* archive,
    const scfa::RRef& ownerRef
  )
  {
    const scfa::TrackedPointerInfo& tracked = scfa::ReadRawPointer(archive, ownerRef);
    if (!tracked.object) {
      return nullptr;
    }

    scfa::RRef source{};
    source.mObj = tracked.object;
    source.mType = tracked.type;
    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, scfa::RTypeOf<moho::CTaskThread>());
    if (upcast.mObj) {
      return static_cast<moho::CTaskThread*>(upcast.mObj);
    }

    const char* const expected = scfa::RTypeOf<moho::CTaskThread>()->GetName();
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "CTaskThread",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(msg.c_str());
  }

  [[nodiscard]] moho::RWeakPtrType<moho::CTaskThread>& WeakPtrCTaskThreadType()
  {
    static moho::RWeakPtrType<moho::CTaskThread> sInstance;
    return sInstance;
  }
} // namespace

/**
 * Rebinds one `WeakPtr<CTaskThread>` node to the intrusive owner chain of the
 * provided thread object.
 */
moho::WeakPtr<moho::CTaskThread>* moho::RelinkWeakPtrCTaskThread(
  moho::WeakPtr<moho::CTaskThread>* const weak,
  moho::CTaskThread* const thread
)
{
  if (!weak) {
    return nullptr;
  }

  weak->ResetFromObject(thread);
  return weak;
}

moho::RWeakPtrType<moho::CTaskThread>::RWeakPtrType()
  : scfa::RType()
  , scfa::RIndexed()
{
  scfa::PreRegisterRType(typeid(moho::WeakPtr<moho::CTaskThread>), this);
}

moho::RWeakPtrType<moho::CTaskThread>::~RWeakPtrType() = default;

const char* moho::RWeakPtrType<moho::CTaskThread>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("WeakPtr<%s>", scfa::RTypeOf<moho::CTaskThread>()->GetName());
  return sName.c_str();
}

void moho::RWeakPtrType<moho::CTaskThread>::Init()
{
  size_ = sizeof(moho::WeakPtr<moho::CTaskThread>);
  version_ = 1;
  serLoadFunc_ = &moho::WeakPtr_CTaskThread::Deserialize;
  serSaveFunc_ = &moho::WeakPtr_CTaskThread::Serialize;
}

fa::string moho::RWeakPtrType<moho::CTaskThread>::GetLexical(
  const scfa::RRef& ref
) const
{
  auto* const weak = static_cast<const moho::WeakPtr<moho::CTaskThread>*>(ref.mObj);
  if (!weak || !weak->HasValue()) {
    return fa::string("NULL");
  }

  const scfa::RRef pointee = MakeCTaskThreadRef(weak->GetObjectPtr());
  if (!pointee.mObj) {
    return fa::string("NULL");
  }

  const fa::string inner = pointee.GetLexical();
  return scfa::STR_Printf("[%s]", inner.c_str());
}

const scfa::RIndexed* moho::RWeakPtrType<moho::CTaskThread>::IsIndexed() const
{
  return this;
}

const scfa::RIndexed* moho::RWeakPtrType<moho::CTaskThread>::IsPointer() const
{
  return this;
}

size_t moho::RWeakPtrType<moho::CTaskThread>::GetCount(
  void* obj
) const
{
  auto* const weak = static_cast<moho::WeakPtr<moho::CTaskThread>*>(obj);
  if (!weak) {
    return 0u;
  }
  return weak->HasValue() ? 1u : 0u;
}

scfa::RRef moho::RWeakPtrType<moho::CTaskThread>::SubscriptIndex(
  void* const obj,
  const int ind
) const
{
  SCFA_ASSERT(ind == 0);
  if (ind != 0) {
    return MakeCTaskThreadRef(nullptr);
  }

  auto* const weak = static_cast<moho::WeakPtr<moho::CTaskThread>*>(obj);
  if (!weak) {
    return MakeCTaskThreadRef(nullptr);
  }

  return MakeCTaskThreadRef(weak->GetObjectPtr());
}

void moho::WeakPtr_CTaskThread::Deserialize(
  scfa::ReadArchive* const archive,
  void* const objectPtr,
  int /*version*/,
  scfa::RRef* ownerRef
)
{
  auto* const weak = static_cast<moho::WeakPtr<moho::CTaskThread>*>(objectPtr);
  SCFA_ASSERT(weak != nullptr);

  const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
  (void)RelinkWeakPtrCTaskThread(weak, ReadPointerCTaskThread(archive, owner));
}

void moho::WeakPtr_CTaskThread::Serialize(
  scfa::WriteArchive* const archive,
  void* const objectPtr,
  int /*version*/,
  scfa::RRef* ownerRef
)
{
  auto* const weak = static_cast<moho::WeakPtr<moho::CTaskThread>*>(objectPtr);
  SCFA_ASSERT(weak != nullptr);

  const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
  const scfa::RRef objectRef = MakeCTaskThreadRef(weak ? weak->GetObjectPtr() : nullptr);
  scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
}

namespace moho
{
  /**
   * Materializes the startup `RWeakPtrType<CTaskThread>` object.
   */
  void register_RWeakPtrType_CTaskThread()
  {
    (void)WeakPtrCTaskThreadType();
  }
} // namespace moho

namespace
{
  struct WeakPtrCTaskThreadReflectionBootstrap
  {
    WeakPtrCTaskThreadReflectionBootstrap()
    {
      moho::register_RWeakPtrType_CTaskThread();
    }
  };

  [[maybe_unused]] WeakPtrCTaskThreadReflectionBootstrap gWeakPtrCTaskThreadReflectionBootstrap;
} // namespace
