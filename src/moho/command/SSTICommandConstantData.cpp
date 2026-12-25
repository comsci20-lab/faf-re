// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/command/SSTICommandConstantData.h"

#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/utils/Global.h"
#include "moho/entity/REntityBlueprintTypeInfo.h"
#include "moho/entity/REntityBlueprint.h"
#include "moho/sim/SimArchiveMode.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  class SSTICommandConstantDataTypeInfo final : public scfa::RType
  {
  public:
    [[nodiscard]] const char* GetName() const override
    {
      return "SSTICommandConstantData";
    }

    void Init() override
    {
      size_ = sizeof(moho::SSTICommandConstantData);
      scfa::RType::Init();
      Finish();
    }
  };

} // namespace

namespace moho
{
  scfa::RType* SSTICommandConstantData::sType = nullptr;

  /**
   * Constructs/preregisters RTTI metadata for `SSTICommandConstantData`.
   */
  scfa::RType* preregister_SSTICommandConstantDataTypeInfo()
  {
    static SSTICommandConstantDataTypeInfo typeInfo;
    scfa::PreRegisterRType(typeid(SSTICommandConstantData), &typeInfo);
    return &typeInfo;
  }

  void SSTICommandConstantData::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->ReadInt(&cmd);

    scfa::RType* const quatType = scfa::RTypeOf<moho::math::Quaternionf>();
    SCFA_ASSERT(quatType != nullptr);
    archive->Read(quatType, &origin, ownerRef);

    archive->ReadFloat(&unk1);
    (void)archive->ReadPointer(&blueprint, &ownerRef);
    archive->ReadString(&unk2);

    if (gSimExactArchive.load(std::memory_order_relaxed)) {
      archive->ReadInt(&mFormationScriptIndex);
    }
  }

  void SSTICommandConstantData::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef ownerRef{};
    archive->WriteInt(cmd);

    scfa::RType* const quatType = scfa::RTypeOf<moho::math::Quaternionf>();
    SCFA_ASSERT(quatType != nullptr);
    archive->Write(quatType, &origin, ownerRef);

    archive->WriteFloat(unk1);

    archive->WritePointer<moho::REntityBlueprint>(blueprint, scfa::TrackedPointerState::Unowned, ownerRef);

    archive->WriteString(const_cast<fa::string*>(&unk2));

    if (gSimExactArchive.load(std::memory_order_relaxed)) {
      archive->WriteInt(mFormationScriptIndex);
    }
  }

} // namespace moho

namespace
{
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SSTICommandConstantDataTypeInfo_0f3565,
  moho::preregister_SSTICommandConstantDataTypeInfo
)

namespace moho
{
  struct SSTICommandConstantDataSerializer : scfa::SerSaveLoadHelper<SSTICommandConstantData>
  {};
} // namespace moho

namespace
{
  moho::SSTICommandConstantDataSerializer gSSTICommandConstantDataSerializer;
} // namespace
