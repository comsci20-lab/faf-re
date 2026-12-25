// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiAttacker.h"
#include "moho/ai/EAiAttackerEvent.h"
#include "moho/ai/EAiAttackerEventTypeInfo.h"
#include "moho/ai/IAiAttackerTypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "legacy/containers/Vector.h"
#include "moho/misc/Listener.h"
#include "moho/unit/core/UnitWeapon.h"
#include "moho/unit/tasks/CAcquireTargetTask.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

scfa::RType* IAiAttacker::sType = nullptr;

namespace moho
{
  class RBroadcasterRType_EAiAttackerEvent final : public scfa::RType
  {
  public:
    /**
     * Deserializes one intrusive `Broadcaster<EAiAttackerEvent>` lane by reading listener pointers until a null
     * sentinel and relinking each listener node into the broadcaster ring.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one intrusive `Broadcaster<EAiAttackerEvent>` lane by writing
     * each listener pointer as `UNOWNED`, terminated by one null pointer.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sizes the reflected broadcaster lane and installs its serializer pair.
     */
    void Init() override
    {
      size_ = sizeof(Broadcaster<EAiAttackerEvent>);
      version_ = 1;
      serLoadFunc_ = &RBroadcasterRType_EAiAttackerEvent::SerLoad;
      serSaveFunc_ = &RBroadcasterRType_EAiAttackerEvent::SerSave;
      Finish();
    }
  };

  class RListenerRType_EAiAttackerEvent final : public scfa::RType
  {
  public:
    /**
     * Pre-registers `Listener<EAiAttackerEvent>` RTTI during object construction.
     */
    RListenerRType_EAiAttackerEvent();

    [[nodiscard]] const char* GetName() const override;

    /**
     * Sizes the reflected listener lane. Unlike the broadcaster side this type
     * carries no serializers and no version stamp.
     */
    void Init() override
    {
      size_ = sizeof(Listener<EAiAttackerEvent>);
      Finish();
    }
  };
} // namespace moho

namespace scfa
{
  class RVectorType_UnitWeaponPtr final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType_UnitWeaponPtr() override = default;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Appends `size=<count>` suffix to the base lexical representation for
     * one `vector<UnitWeapon*>` payload.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    void Init() override;

    /**
     * Deserializes one `fa::vector<moho::UnitWeapon*>` payload from archive
     * count + reflected pointer lanes.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Save mirror of `SerLoad`: writes the element count, then each weapon as
     * an unowned tracked pointer.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    size_t GetCount(void* obj) const override;
    void SetCount(void* obj, int count) const override;
  };

  class RVectorType_CAcquireTargetTaskPtr final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType_CAcquireTargetTaskPtr() override = default;

    [[nodiscard]] const char* GetName() const override;

    /**
     * Appends `size=<count>` suffix to the base lexical representation for
     * one `vector<CAcquireTargetTask*>` payload.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    void Init() override;

    /**
     * Deserializes one `fa::vector<moho::CAcquireTargetTask*>` payload from
     * archive count + pointer lanes.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one `fa::vector<moho::CAcquireTargetTask*>` payload as
     * count + unowned reflected pointer lanes.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    size_t GetCount(void* obj) const override;
    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace
{
  using BroadcasterAttackerType = moho::RBroadcasterRType_EAiAttackerEvent;
  using ListenerAttackerType = moho::RListenerRType_EAiAttackerEvent;
  using UnitWeaponPtrVectorType = scfa::RVectorType_UnitWeaponPtr;
  using CAcquireTargetTaskPtrVectorType = scfa::RVectorType_CAcquireTargetTaskPtr;

  using UnitWeaponPtrVector = fa::vector<moho::UnitWeapon*>;
  using CAcquireTargetTaskPtrVector = fa::vector<moho::CAcquireTargetTask*>;

  [[nodiscard]] BroadcasterAttackerType* AcquireBroadcasterAttackerType()
  {
    static BroadcasterAttackerType sInstance;
    return &sInstance;
  }

  [[nodiscard]] ListenerAttackerType* AcquireListenerAttackerType()
  {
    static ListenerAttackerType sInstance;
    return &sInstance;
  }

  [[nodiscard]] UnitWeaponPtrVectorType* AcquireUnitWeaponPtrVectorType()
  {
    static UnitWeaponPtrVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] CAcquireTargetTaskPtrVectorType* AcquireCAcquireTargetTaskPtrVectorType()
  {
    static CAcquireTargetTaskPtrVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RType* ResolveUnitWeaponPtrType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::UnitWeapon*));
      if (!cached) {
        cached = scfa::REF_FindTypeNamed("UnitWeapon *");
      }
    }
    return cached;
  }

  [[nodiscard]] scfa::RType* ResolveCAcquireTargetTaskPtrType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::CAcquireTargetTask*));
      if (!cached) {
        cached = scfa::REF_FindTypeNamed("CAcquireTargetTask *");
      }
    }
    return cached;
  }

  [[nodiscard]] scfa::RType* ResolveEAiAttackerEventType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::EAiAttackerEvent));
      if (!cached) {
        cached = scfa::REF_FindTypeNamed("EAiAttackerEvent");
      }
    }
    return cached;
  }

  template <class TVector>
  [[nodiscard]] fa::string MakeVectorLexical(
    const scfa::RType* const ownerType,
    const scfa::RRef& ref,
    const TVector* vec
  )
  {
    const fa::string base = ownerType != nullptr ? ownerType->scfa::RType::GetLexical(ref) : fa::string("vector");
    const int size = vec ? static_cast<int>(vec->size()) : 0;
    return scfa::STR_Printf("%s, size=%d", base.c_str(), size);
  }

} // namespace

/**
 * Pre-registers `Listener<EAiAttackerEvent>` RTTI during object construction.
 */
moho::RListenerRType_EAiAttackerEvent::RListenerRType_EAiAttackerEvent()
  : scfa::RType()
{
  scfa::PreRegisterRType(typeid(moho::Listener<moho::EAiAttackerEvent>), this);
}

/**
 * Builds the runtime type name `Broadcaster<EAiAttackerEvent>` once from the
 * registered enum reflection type name and returns it.
 */
const char* moho::RBroadcasterRType_EAiAttackerEvent::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("Broadcaster<%s>", ResolveEAiAttackerEventType()->GetName());
  return sName.c_str();
}

/**
 * Builds the runtime type name `Listener<EAiAttackerEvent>` once from the
 * registered enum reflection type name and returns it.
 */
const char* moho::RListenerRType_EAiAttackerEvent::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("Listener<%s>", ResolveEAiAttackerEventType()->GetName());
  return sName.c_str();
}

/**
 * Reads listener pointers until a null sentinel and relinks each listener's
 * intrusive broadcaster node before the destination broadcaster sentinel.
 */
void moho::RBroadcasterRType_EAiAttackerEvent::SerLoad(
  scfa::ReadArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const ownerRef
)
{
  auto* const broadcaster = static_cast<moho::Broadcaster<moho::EAiAttackerEvent>*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(broadcaster != nullptr);
  if (!archive || !broadcaster) {
    return;
  }

  moho::Listener<moho::EAiAttackerEvent>* listener = nullptr;
  archive->ReadPointer(&listener, ownerRef);
  while (listener != nullptr) {
    broadcaster->AddListener(listener);
    archive->ReadPointer(&listener, ownerRef);
  }
}

/**
 * Serializes one intrusive `Broadcaster<EAiAttackerEvent>` lane by writing each linked listener as an unowned pointer
 * and terminating with one null pointer record.
 */
void moho::RBroadcasterRType_EAiAttackerEvent::SerSave(
  scfa::WriteArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const
)
{
  auto* const broadcaster = static_cast<moho::Broadcaster<moho::EAiAttackerEvent>*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(broadcaster != nullptr);
  if (!archive || !broadcaster) {
    return;
  }

  const scfa::RRef nullOwner{};

  for (moho::Listener<moho::EAiAttackerEvent>* const listener : broadcaster->mListeners.owners()) {
    archive->WritePointer<moho::Listener<moho::EAiAttackerEvent>>(
      listener, scfa::TrackedPointerState::Unowned, nullOwner
    );
  }

  archive->WritePointer<moho::Listener<moho::EAiAttackerEvent>>(nullptr, scfa::TrackedPointerState::Unowned, nullOwner);
}

/**
 * Formats the reflected type name for `fa::vector<moho::UnitWeapon*>` once
 * from `UnitWeapon::GetPointerType()` and returns it.
 */
const char* scfa::RVectorType_UnitWeaponPtr::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("vector<%s>", moho::UnitWeapon::GetPointerType()->GetName());
  return sName.c_str();
}

/**
 * Appends `size=<count>` suffix to the base lexical representation for one
 * `vector<UnitWeapon*>` payload.
 */
fa::string scfa::RVectorType_UnitWeaponPtr::GetLexical(
  const scfa::RRef& ref
) const
{
  return MakeVectorLexical(this, ref, static_cast<const UnitWeaponPtrVector*>(ref.mObj));
}

const scfa::RIndexed* scfa::RVectorType_UnitWeaponPtr::IsIndexed() const
{
  return this;
}

void scfa::RVectorType_UnitWeaponPtr::Init()
{
  size_ = sizeof(UnitWeaponPtrVector);
  version_ = 1;
  serLoadFunc_ = &RVectorType_UnitWeaponPtr::SerLoad;
  serSaveFunc_ = &RVectorType_UnitWeaponPtr::SerSave;
}

/**
 * Reads a uint element count, then that many reflected `moho::UnitWeapon*` entries via ReadPointer_UnitWeapon, and
 * replaces the destination `fa::vector<moho::UnitWeapon*>` storage in a single assignment.
 */
void scfa::RVectorType_UnitWeaponPtr::SerLoad(
  scfa::ReadArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const ownerRef
)
{
  auto* const storage = static_cast<UnitWeaponPtrVector*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(storage != nullptr);
  if (!archive || !storage) {
    return;
  }

  unsigned int count = 0;
  archive->ReadCount(&count);

  UnitWeaponPtrVector loaded{};
  loaded.reserve(static_cast<std::size_t>(count));
  for (unsigned int i = 0; i < count; ++i) {
    moho::UnitWeapon* value = nullptr;
    archive->ReadPointer(&value, ownerRef);
    loaded.push_back(value);
  }

  *storage = loaded;
}

/**
 * Save mirror of `SerLoad`: writes the element count, then each weapon as an unowned tracked pointer. Without this the
 * type could read a weapon-pointer vector back but had no way to write one.
 */
void scfa::RVectorType_UnitWeaponPtr::SerSave(
  scfa::WriteArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const
)
{
  const auto* const storage = static_cast<const UnitWeaponPtrVector*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(storage != nullptr);
  if (!archive || !storage) {
    return;
  }

  const auto count = static_cast<unsigned int>(storage->size());
  archive->WriteUInt(count);

  const scfa::RRef ownerRef{};
  for (unsigned int i = 0; i < count; ++i) {
    archive->WritePointer<moho::UnitWeapon>((*storage)[i], scfa::TrackedPointerState::Unowned, ownerRef);
  }
}

scfa::RRef scfa::RVectorType_UnitWeaponPtr::SubscriptIndex(
  void* const obj,
  const int ind
) const
{
  auto* const storage = static_cast<UnitWeaponPtrVector*>(obj);
  scfa::RRef out{};
  out.mObj = nullptr;
  out.mType = ResolveUnitWeaponPtrType();
  if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= storage->size()) {
    return out;
  }

  out.mObj = &(*storage)[static_cast<std::size_t>(ind)];
  return out;
}

size_t scfa::RVectorType_UnitWeaponPtr::GetCount(
  void* const obj
) const
{
  const auto* const storage = static_cast<const UnitWeaponPtrVector*>(obj);
  return storage ? storage->size() : 0u;
}

void scfa::RVectorType_UnitWeaponPtr::SetCount(
  void* const obj,
  const int count
) const
{
  auto* const storage = static_cast<UnitWeaponPtrVector*>(obj);
  SCFA_ASSERT(storage != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!storage || count < 0) {
    return;
  }

  storage->resize(static_cast<std::size_t>(count), nullptr);
}

/**
 * Formats the reflected type name for `fa::vector<moho::CAcquireTargetTask*>`
 * once from `CAcquireTargetTask::GetPointerType()` and returns it.
 */
const char* scfa::RVectorType_CAcquireTargetTaskPtr::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("vector<%s>", moho::CAcquireTargetTask::GetPointerType()->GetName());
  return sName.c_str();
}

/**
 * Appends `size=<count>` suffix to the base lexical representation for one
 * `vector<CAcquireTargetTask*>` payload.
 */
fa::string scfa::RVectorType_CAcquireTargetTaskPtr::GetLexical(
  const scfa::RRef& ref
) const
{
  return MakeVectorLexical(this, ref, static_cast<const CAcquireTargetTaskPtrVector*>(ref.mObj));
}

const scfa::RIndexed* scfa::RVectorType_CAcquireTargetTaskPtr::IsIndexed() const
{
  return this;
}

void scfa::RVectorType_CAcquireTargetTaskPtr::Init()
{
  size_ = sizeof(CAcquireTargetTaskPtrVector);
  version_ = 1;
  serLoadFunc_ = &RVectorType_CAcquireTargetTaskPtr::SerLoad;
  serSaveFunc_ = &RVectorType_CAcquireTargetTaskPtr::SerSave;
}

/**
 * Deserializes one `vector<CAcquireTargetTask*>` payload from archive count +
 * pointer lanes and replaces destination storage in one assignment.
 */
void scfa::RVectorType_CAcquireTargetTaskPtr::SerLoad(
  scfa::ReadArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const ownerRef
)
{
  auto* const storage = static_cast<CAcquireTargetTaskPtrVector*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(storage != nullptr);
  if (!archive || !storage) {
    return;
  }

  unsigned int count = 0;
  archive->ReadCount(&count);

  CAcquireTargetTaskPtrVector loaded{};
  loaded.reserve(static_cast<std::size_t>(count));
  for (unsigned int i = 0; i < count; ++i) {
    moho::CAcquireTargetTask* value = nullptr;
    archive->ReadPointer(&value, ownerRef);
    loaded.push_back(value);
  }

  *storage = std::move(loaded);
}

/**
 * Serializes one `vector<CAcquireTargetTask*>` payload as count + unowned
 * reflected pointer entries.
 */
void scfa::RVectorType_CAcquireTargetTaskPtr::SerSave(
  scfa::WriteArchive* const archive,
  void* const objectPtr,
  const int,
  scfa::RRef* const
)
{
  const auto* const storage = static_cast<const CAcquireTargetTaskPtrVector*>(objectPtr);
  SCFA_ASSERT(archive != nullptr);
  SCFA_ASSERT(storage != nullptr);
  if (!archive || !storage) {
    return;
  }

  const unsigned int count = static_cast<unsigned int>(storage->size());
  archive->WriteUInt(count);

  const scfa::RRef nullOwner{};
  for (unsigned int i = 0; i < count; ++i) {
    archive->WritePointer<moho::CAcquireTargetTask>(
      (*storage)[static_cast<std::size_t>(i)], scfa::TrackedPointerState::Unowned, nullOwner
    );
  }
}

scfa::RRef scfa::RVectorType_CAcquireTargetTaskPtr::SubscriptIndex(
  void* const obj,
  const int ind
) const
{
  auto* const storage = static_cast<CAcquireTargetTaskPtrVector*>(obj);
  scfa::RRef out{};
  out.mObj = nullptr;
  out.mType = ResolveCAcquireTargetTaskPtrType();
  if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= storage->size()) {
    return out;
  }

  out.mObj = &(*storage)[static_cast<std::size_t>(ind)];
  return out;
}

size_t scfa::RVectorType_CAcquireTargetTaskPtr::GetCount(
  void* const obj
) const
{
  const auto* const storage = static_cast<const CAcquireTargetTaskPtrVector*>(obj);
  return storage ? storage->size() : 0u;
}

void scfa::RVectorType_CAcquireTargetTaskPtr::SetCount(
  void* const obj,
  const int count
) const
{
  auto* const storage = static_cast<CAcquireTargetTaskPtrVector*>(obj);
  SCFA_ASSERT(storage != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!storage || count < 0) {
    return;
  }

  storage->resize(static_cast<std::size_t>(count), nullptr);
}

/**
 * Installs the interface vtable; the `Broadcaster` base self-links the
 * listener ring.
 */
IAiAttacker::IAiAttacker() = default;

/**
 * Nothing of its own: the `Broadcaster` base's destructor unlinks the listener ring.
 */
IAiAttacker::~IAiAttacker() = default;

/**
 * Constructs/preregisters RTTI metadata for `Broadcaster<EAiAttackerEvent>`.
 */
scfa::RType* moho::preregister_RBroadcasterRType_EAiAttackerEvent()
{
  auto* const type = AcquireBroadcasterAttackerType();
  scfa::PreRegisterRType(typeid(moho::Broadcaster<moho::EAiAttackerEvent>), type);
  return type;
}

/**
 * Registers the broadcaster reflection lane for `EAiAttackerEvent` and
 * installs process-exit cleanup.
 */
void moho::register_RBroadcasterRType_EAiAttackerEvent()
{
  (void)preregister_RBroadcasterRType_EAiAttackerEvent();
}

/**
 * Registers the listener reflection lane for `EAiAttackerEvent` and installs
 * process-exit cleanup.
 */
void moho::register_RListenerRType_EAiAttackerEvent()
{
  (void)AcquireListenerAttackerType();
}

/**
 * Constructs/preregisters RTTI metadata for
 * `fa::vector<moho::UnitWeapon*>`.
 */
scfa::RType* moho::preregister_RVectorType_UnitWeaponPtr()
{
  auto* const type = AcquireUnitWeaponPtrVectorType();
  scfa::PreRegisterRType(typeid(fa::vector<moho::UnitWeapon*>), type);
  return type;
}

/**
 * Constructs/preregisters RTTI metadata for
 * `fa::vector<moho::CAcquireTargetTask*>`.
 */
scfa::RType* moho::preregister_RVectorType_CAcquireTargetTaskPtr()
{
  auto* const type = AcquireCAcquireTargetTaskPtrVectorType();
  scfa::PreRegisterRType(typeid(fa::vector<moho::CAcquireTargetTask*>), type);
  return type;
}

/**
 * Registers `fa::vector<UnitWeapon*>` reflection metadata and installs
 * process-exit cleanup.
 */
void moho::register_RVectorType_UnitWeaponPtr()
{
  (void)preregister_RVectorType_UnitWeaponPtr();
}

/**
 * Registers `fa::vector<CAcquireTargetTask*>` reflection metadata and
 * installs process-exit cleanup.
 */
void moho::register_RVectorType_CAcquireTargetTaskPtr()
{
  (void)preregister_RVectorType_CAcquireTargetTaskPtr();
}

namespace
{
  struct IAiAttackerReflectionBootstrap
  {
    IAiAttackerReflectionBootstrap()
    {
      moho::register_EAiAttackerEventTypeInfo();
      (void)moho::register_IAiAttackerTypeInfo();
      (void)moho::register_RBroadcasterRType_EAiAttackerEvent();
      (void)moho::register_RListenerRType_EAiAttackerEvent();
      (void)moho::register_RVectorType_UnitWeaponPtr();
      (void)moho::register_RVectorType_CAcquireTargetTaskPtr();
    }
  };

  [[maybe_unused]] IAiAttackerReflectionBootstrap gIAiAttackerReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_RBroadcasterRType_EAiAttackerEvent_1874e7,
  moho::preregister_RBroadcasterRType_EAiAttackerEvent
)
SCFA_PREREGISTER_INIT(
  preregister_RVectorType_UnitWeaponPtr_1874e7,
  moho::preregister_RVectorType_UnitWeaponPtr
)
SCFA_PREREGISTER_INIT(
  preregister_RVectorType_CAcquireTargetTaskPtr_1874e7,
  moho::preregister_RVectorType_CAcquireTargetTaskPtr
)
