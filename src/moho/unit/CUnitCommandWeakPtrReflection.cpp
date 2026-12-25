// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/CUnitCommandWeakPtrReflection.h"

#include <new>
#include <stdexcept>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/SerializationError.h"
#include "scfa/core/utils/Global.h"
#include "legacy/containers/Vector.h"
#include "moho/unit/Broadcaster.h"
#include "moho/unit/CUnitCommand.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using WeakPtrType = moho::RWeakPtrType<moho::CUnitCommand>;
  using WeakPtrVector = fa::vector<moho::WeakPtr<moho::CUnitCommand>>;
  using WeakPtrVectorType = scfa::RVectorType<moho::WeakPtr<moho::CUnitCommand>>;

  [[nodiscard]] WeakPtrType* AcquireWeakPtrType()
  {
    static WeakPtrType sInstance;
    return &sInstance;
  }

  [[nodiscard]] WeakPtrVectorType* AcquireWeakPtrVectorType()
  {
    static WeakPtrVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RType* CachedCUnitCommandType()
  {
    scfa::RType* cached = moho::CUnitCommand::sType;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::CUnitCommand));
      moho::CUnitCommand::sType = cached;
    }
    return cached;
  }

  [[nodiscard]] scfa::RType* CachedWeakPtrCUnitCommandType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::LookupRType(typeid(moho::WeakPtr<moho::CUnitCommand>));
      if (!cached) {
        cached = moho::register_WeakPtr_CUnitCommand_Type_00();
      }
    }
    return cached;
  }

  [[nodiscard]] scfa::RRef MakeCUnitCommandRef(
    moho::CUnitCommand* command
  )
  {
    scfa::RRef out{};
    out.mObj = nullptr;
    out.mType = CachedCUnitCommandType();
    if (!command) {
      return out;
    }

    scfa::RType* dynamicType = CachedCUnitCommandType();
    try {
      dynamicType = scfa::LookupRType(typeid(*command));
    } catch (...) {
      dynamicType = CachedCUnitCommandType();
    }

    std::int32_t baseOffset = 0;
    const bool isDerived = dynamicType != nullptr && CachedCUnitCommandType() != nullptr &&
      dynamicType->IsDerivedFrom(CachedCUnitCommandType(), &baseOffset);

    out.mObj = isDerived ? scfa::CompleteObject(command, baseOffset) : static_cast<void*>(command);
    out.mType = dynamicType ? dynamicType : CachedCUnitCommandType();
    return out;
  }

  [[nodiscard]] scfa::RRef MakeWeakPtrCUnitCommandRef(
    moho::WeakPtr<moho::CUnitCommand>* value
  )
  {
    scfa::RRef out{};
    out.mObj = value;
    out.mType = CachedWeakPtrCUnitCommandType();
    return out;
  }

  [[nodiscard]] moho::CUnitCommand* ReadPointerCUnitCommand(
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

    const scfa::RRef upcast = scfa::REF_UpcastPtr(source, CachedCUnitCommandType());
    if (upcast.mObj) {
      return static_cast<moho::CUnitCommand*>(upcast.mObj);
    }

    const char* const expected = CachedCUnitCommandType() ? CachedCUnitCommandType()->GetName() : "CUnitCommand";
    const char* const actual = source.GetTypeName();
    const fa::string msg = scfa::STR_Printf(
      "Archive read failure: expected a pointer to some object of type \"%s\", but found an object of type \"%s\" "
      "instead",
      expected ? expected : "CUnitCommand",
      actual ? actual : "null"
    );
    throw scfa::SerializationError(msg.c_str());
  }

  void LoadWeakPtrCUnitCommandVector(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = static_cast<WeakPtrVector*>(objectPtr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    // `clear()`: each weak node's destructor unlinks it from its owner chain.
    storage->clear();

    const std::size_t targetCount = static_cast<std::size_t>(count);
    if (targetCount > 0u) {
      storage->reserve(targetCount);
      storage->insert(storage->end(), targetCount, moho::WeakPtr<moho::CUnitCommand>{});
    }

    scfa::RType* const weakType = CachedWeakPtrCUnitCommandType();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(weakType, &(*storage)[i], owner);
    }
  }

  void SaveWeakPtrCUnitCommandVector(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = static_cast<const WeakPtrVector*>(objectPtr);
    if (!archive || !storage) {
      return;
    }

    const unsigned int count = static_cast<unsigned int>(storage->size());
    archive->WriteUInt(count);

    scfa::RType* const weakType = CachedWeakPtrCUnitCommandType();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(weakType, &(*storage)[i], owner);
    }
  }
} // namespace

namespace moho
{
  const char* RWeakPtrType<CUnitCommand>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("WeakPtr<%s>", CachedCUnitCommandType()->GetName());
    return sName.c_str();
  }

  void RWeakPtrType<CUnitCommand>::Init()
  {
    size_ = sizeof(WeakPtr<CUnitCommand>);
    version_ = 1;
    serLoadFunc_ = &WeakPtr_CUnitCommand::Deserialize;
    serSaveFunc_ = &WeakPtr_CUnitCommand::Serialize;
  }

  fa::string RWeakPtrType<CUnitCommand>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const weak = static_cast<const WeakPtr<CUnitCommand>*>(ref.mObj);
    if (!weak || !weak->HasValue()) {
      return fa::string("NULL");
    }

    const scfa::RRef pointeeRef = MakeCUnitCommandRef(weak->GetObjectPtr());
    if (!pointeeRef.mObj) {
      return fa::string("NULL");
    }

    const fa::string inner = pointeeRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  const scfa::RIndexed* RWeakPtrType<CUnitCommand>::IsIndexed() const
  {
    return this;
  }

  const scfa::RIndexed* RWeakPtrType<CUnitCommand>::IsPointer() const
  {
    return this;
  }

  size_t RWeakPtrType<CUnitCommand>::GetCount(
    void* obj
  ) const
  {
    auto* const weak = static_cast<WeakPtr<CUnitCommand>*>(obj);
    return (weak && weak->HasValue()) ? 1u : 0u;
  }

  scfa::RRef RWeakPtrType<CUnitCommand>::SubscriptIndex(
    void* obj,
    int ind
  ) const
  {
    SCFA_ASSERT(ind == 0);

    auto* const weak = static_cast<WeakPtr<CUnitCommand>*>(obj);
    return MakeCUnitCommandRef(weak ? weak->GetObjectPtr() : nullptr);
  }

  void WeakPtr_CUnitCommand::Deserialize(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<CUnitCommand>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    weak->ResetFromObject(ReadPointerCUnitCommand(archive, owner));
  }

  void WeakPtr_CUnitCommand::Serialize(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const weak = static_cast<WeakPtr<CUnitCommand>*>(objectPtr);
    if (!archive || !weak) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    const scfa::RRef objectRef = MakeCUnitCommandRef(weak->GetObjectPtr());
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Unowned, owner);
  }

  scfa::RType* register_WeakPtr_CUnitCommand_Type_00()
  {
    WeakPtrType* const type = AcquireWeakPtrType();
    scfa::PreRegisterRType(typeid(WeakPtr<CUnitCommand>), type);
    return type;
  }

  void register_WeakPtr_CUnitCommand_Type()
  {
    (void)register_WeakPtr_CUnitCommand_Type_00();
  }

  scfa::RType* register_WeakPtr_CUnitCommand_VectorType_00()
  {
    WeakPtrVectorType* const type = AcquireWeakPtrVectorType();
    scfa::PreRegisterRType(typeid(fa::vector<WeakPtr<CUnitCommand>>), type);
    return type;
  }

  void register_WeakPtr_CUnitCommand_VectorType()
  {
    (void)register_WeakPtr_CUnitCommand_VectorType_00();
  }
} // namespace moho

namespace scfa
{
  RVectorType<moho::WeakPtr<moho::CUnitCommand>>::~RVectorType() = default;

  const char* RVectorType<moho::WeakPtr<moho::CUnitCommand>>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("vector<%s>", CachedWeakPtrCUnitCommandType()->GetName());
    return sName.c_str();
  }

  void RVectorType<moho::WeakPtr<moho::CUnitCommand>>::Init()
  {
    size_ = sizeof(WeakPtrVector);
    version_ = 1;
    serLoadFunc_ = &LoadWeakPtrCUnitCommandVector;
    serSaveFunc_ = &SaveWeakPtrCUnitCommandVector;
  }

  fa::string RVectorType<moho::WeakPtr<moho::CUnitCommand>>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RVectorType<moho::WeakPtr<moho::CUnitCommand>>::IsIndexed() const
  {
    return this;
  }

  size_t RVectorType<moho::WeakPtr<moho::CUnitCommand>>::GetCount(
    void* obj
  ) const
  {
    const auto* const storage = static_cast<const WeakPtrVector*>(obj);
    return storage ? storage->size() : 0u;
  }

  void RVectorType<moho::WeakPtr<moho::CUnitCommand>>::SetCount(
    void* obj,
    int count
  ) const
  {
    auto* const storage = static_cast<WeakPtrVector*>(obj);
    SCFA_ASSERT(storage != nullptr);
    SCFA_ASSERT(count >= 0);
    if (!storage || count < 0) {
      return;
    }

    // `resize(count)`: shrinking erases the tail (each weak node's destructor
    // unlinks it); growing fill-constructs value-initialised links.
    storage->resize(static_cast<std::size_t>(count));
  }

  scfa::RRef RVectorType<moho::WeakPtr<moho::CUnitCommand>>::SubscriptIndex(
    void* obj,
    int ind
  ) const
  {
    auto* const storage = static_cast<WeakPtrVector*>(obj);
    SCFA_ASSERT(storage != nullptr);
    SCFA_ASSERT(ind >= 0);
    SCFA_ASSERT(storage != nullptr && static_cast<std::size_t>(ind) < storage->size());

    if (!storage || ind < 0 || static_cast<std::size_t>(ind) >= storage->size()) {
      return MakeWeakPtrCUnitCommandRef(nullptr);
    }

    return MakeWeakPtrCUnitCommandRef(&(*storage)[static_cast<std::size_t>(ind)]);
  }
} // namespace scfa

namespace
{
  struct CUnitCommandWeakPtrReflectionBootstrap
  {
    CUnitCommandWeakPtrReflectionBootstrap()
    {
      (void)moho::register_Broadcaster_ECommandEvent_RTypeStartup();
      (void)moho::register_WeakPtr_CUnitCommand_Type();
      (void)moho::register_WeakPtr_CUnitCommand_VectorType();
    }
  };

  CUnitCommandWeakPtrReflectionBootstrap gCUnitCommandWeakPtrReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakPtr_CUnitCommand_Type_00_c8c64f,
  moho::register_WeakPtr_CUnitCommand_Type_00
)
SCFA_PREREGISTER_INIT(
  register_WeakPtr_CUnitCommand_VectorType_00_c8c64f,
  moho::register_WeakPtr_CUnitCommand_VectorType_00
)
