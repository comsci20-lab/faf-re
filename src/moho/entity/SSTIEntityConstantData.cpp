// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/SSTIEntityConstantData.h"

#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/command/SSTITarget.h"
#include "moho/entity/REntityBlueprintTypeInfo.h"
#include "moho/entity/REntityBlueprint.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  class SSTIEntityConstantDataTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "SSTIEntityConstantData";
    }

    void Init() override
    {
      size_ = sizeof(moho::SSTIEntityConstantData);
      scfa::RType::Init();
      Finish();
    }
  };

  /**
   * codebase (vtable + `moho::TDatListItem` link pair + load/save callback
   * lanes).
   */
  struct SSTIEntityConstantDataSerializerHelperNode : public scfa::SerHelperBase
  {
    /**
     * Default-constructs the `scfa::SerHelperBase` base (self-links `this` and splices it into the pending
     * `sNewHelpers` list), binds the load/save callbacks and installs this helper's vtable.
     */
    SSTIEntityConstantDataSerializerHelperNode();

    /**
     * Unlinks this helper node from the serializer-helper list (the
     * `TDatListItem` base destructor).
     */
    ~SSTIEntityConstantDataSerializerHelperNode() = default;

    /**
     * Binds this helper's already-cited load/save callbacks (`DeserializeSSTIEntityConstantDataSerializerCallback` /
     * `SerializeSSTIEntityConstantDataSerializerCallback`) onto `SSTIEntityConstantData`'s reflected type descriptor.
     */
    void Init() override
    {
      scfa::RType* const type = scfa::RTypeOf<moho::SSTIEntityConstantData>();
      SCFA_ASSERT(type != nullptr);
      SCFA_ASSERT(type->serLoadFunc_ == nullptr);
      type->serLoadFunc_ = mSerLoadFunc;
      SCFA_ASSERT(type->serSaveFunc_ == nullptr);
      type->serSaveFunc_ = mSerSaveFunc;
    }

    scfa::RType::load_func_t mSerLoadFunc = nullptr;
    scfa::RType::save_func_t mSerSaveFunc = nullptr;
  };

  SSTIEntityConstantDataSerializerHelperNode gSSTIEntityConstantDataSerializer;

  /**
   * Reflection load-callback facade for `SSTIEntityConstantData`. Forwards the reflected object pointer to
   * `SSTIEntityConstantData::MemberDeserialize`; `version` and the owner-ref lane are unused by the member.
   */
  void DeserializeSSTIEntityConstantDataSerializerCallback(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    auto* const data = static_cast<moho::SSTIEntityConstantData*>(objectPtr);
    if (data == nullptr) {
      return;
    }
    data->MemberDeserialize(archive);
  }

  /**
   * Reflection save-callback facade for `SSTIEntityConstantData`. Forwards the reflected object pointer to
   * `SSTIEntityConstantData::MemberSerialize`; `version` and the owner-ref lane are unused by the member.
   */
  void SerializeSSTIEntityConstantDataSerializerCallback(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    const auto* const data = static_cast<const moho::SSTIEntityConstantData*>(objectPtr);
    if (data == nullptr) {
      return;
    }
    data->MemberSerialize(archive);
  }

  /**
   * Binds this helper's load/save callbacks.
   */
  SSTIEntityConstantDataSerializerHelperNode::SSTIEntityConstantDataSerializerHelperNode()
    : mSerLoadFunc(&DeserializeSSTIEntityConstantDataSerializerCallback)
    , mSerSaveFunc(&SerializeSSTIEntityConstantDataSerializerCallback)
  {}

  [[nodiscard]] scfa::RType* ResolveEntIdType()
  {
    static scfa::RType* sType = nullptr;
    if (sType == nullptr) {
      sType = scfa::RTypeOf<moho::EntIdValue>();
    }
    return sType;
  }

  /**
   * Deserializes one reflected `EntId` value lane using lazy type lookup.
   */
  void DeserializeEntIdField(
    void* const valueStorage,
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr || valueStorage == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};
    scfa::RType* const entIdType = ResolveEntIdType();
    SCFA_ASSERT(entIdType != nullptr);
    archive->Read(entIdType, valueStorage, nullOwner);
  }

  /**
   * Serializes one reflected `EntId` value lane using lazy type lookup.
   */
  void SerializeEntIdField(
    const void* const valueStorage,
    scfa::WriteArchive* const archive
  )
  {
    if (archive == nullptr || valueStorage == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};
    scfa::RType* const entIdType = ResolveEntIdType();
    SCFA_ASSERT(entIdType != nullptr);
    archive->Write(entIdType, valueStorage, nullOwner);
  }
} // namespace

namespace moho
{
  /**
   * Constructs/preregisters RTTI metadata for `SSTIEntityConstantData`.
   */
  scfa::RType* preregister_SSTIEntityConstantDataTypeInfo()
  {
    static SSTIEntityConstantDataTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(SSTIEntityConstantData), &typeInfo);
    return &typeInfo;
  }

  /**
   * Deserializes entity id, unowned entity-blueprint pointer, and creation tick.
   */
  void SSTIEntityConstantData::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};

    DeserializeEntIdField(&mEntityId, archive);
    archive->ReadPointer(&mBlueprint, &nullOwner);
    archive->ReadUInt(&mTickCreated);
  }

  /**
   * Serializes entity id, unowned entity-blueprint pointer, and creation tick.
   */
  void SSTIEntityConstantData::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (archive == nullptr) {
      return;
    }

    const scfa::RRef nullOwner{};

    SerializeEntIdField(&mEntityId, archive);

    archive->WritePointer<moho::REntityBlueprint>(mBlueprint, scfa::TrackedPointerState::Unowned, nullOwner);

    archive->WriteUInt(mTickCreated);
  }

  // `SSTIEntityConstantDataSerializer:: Serialize` above already calls
  // `SSTIEntityConstantData::MemberSerialize` directly.
} // namespace moho

namespace
{
  struct SSTIEntityConstantDataTypeInfoBootstrap
  {
    SSTIEntityConstantDataTypeInfoBootstrap()
    {
      (void)moho::preregister_SSTIEntityConstantDataTypeInfo();
    }
  };

  [[maybe_unused]] SSTIEntityConstantDataTypeInfoBootstrap gSSTIEntityConstantDataTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSTIEntityConstantDataTypeInfo_f23d45,
  moho::preregister_SSTIEntityConstantDataTypeInfo
)
