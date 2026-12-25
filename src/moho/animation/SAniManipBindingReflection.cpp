// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/animation/IAniManipulator.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/animation/CAniPose.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  class SAniManipBindingTypeInfo final : public scfa::RType
  {
  public:
    ~SAniManipBindingTypeInfo() override;
    [[nodiscard]] const char* GetName() const override;
    void Init() override;
  };

  /**
   * Constructs/preregisters startup RTTI metadata for `SAniManipBinding`.
   */
  scfa::RType* preregister_SAniManipBindingTypeInfo();

  /**
   * Preregisters `SAniManipBinding` RTTI.
   */
  void register_SAniManipBindingTypeInfo();

  /**
   * Constructs/preregisters startup RTTI metadata for `scfa::fastvector<SAniManipBinding>`.
   */
  scfa::RType* preregister_FastVectorSAniManipBindingType();

  /**
   * Preregisters `fastvector<SAniManipBinding>` RTTI.
   */
  void register_FastVectorSAniManipBindingType();
} // namespace moho

namespace scfa
{
  template <class T>
  class RFastVectorType;

  template <>
  class RFastVectorType<moho::SAniManipBinding> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    void Init() override;
    /**
     * Returns a reflected reference to one animation binding.
     */
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    /**
     * Returns the number of live animation bindings.
     */
    size_t GetCount(void* obj) const override;
    /**
     * Resizes animation bindings while preserving inline storage ownership.
     */
    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace
{
  using SAniManipBindingTypeInfo = moho::SAniManipBindingTypeInfo;
  using FastVectorSAniManipBindingType = scfa::RFastVectorType<moho::SAniManipBinding>;

  [[nodiscard]] SAniManipBindingTypeInfo* AcquireSAniManipBindingTypeInfo()
  {
    static SAniManipBindingTypeInfo sInstance;
    return &sInstance;
  }

  [[nodiscard]] FastVectorSAniManipBindingType* AcquireFastVectorSAniManipBindingType()
  {
    static FastVectorSAniManipBindingType sInstance;
    return &sInstance;
  }

  struct SAniManipBindingInline
  {
    moho::SAniManipBinding* begin = nullptr;
    moho::SAniManipBinding* end = nullptr;
    moho::SAniManipBinding* capacityEnd = nullptr;
    moho::SAniManipBinding* inlineStorage = nullptr;
  };

  /**
   * Loads a `fastvector<SAniManipBinding>` runtime view and deserializes each element.
   */
  void LoadFastVectorSAniManipBinding(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAniManipBinding>*>(objectPtr);
    moho::SAniManipBinding fill{};
    vec.resize(static_cast<std::size_t>(count), fill);

    scfa::RType* const elementType = scfa::RTypeOf<moho::SAniManipBinding>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(elementType, &vec[i], owner);
    }
  }

  /**
   * Saves a `fastvector<SAniManipBinding>` runtime view and serializes each element.
   */
  void SaveFastVectorSAniManipBinding(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAniManipBinding>*>(objectPtr);
    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);

    scfa::RType* const elementType = scfa::RTypeOf<moho::SAniManipBinding>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(elementType, &vec[i], owner);
    }
  }
} // namespace

namespace moho
{
  scfa::RType* SAniManipBinding::sType = nullptr;

  SAniManipBindingTypeInfo::~SAniManipBindingTypeInfo() = default;

  const char* SAniManipBindingTypeInfo::GetName() const
  {
    return "SAniManipBinding";
  }

  void SAniManipBindingTypeInfo::Init()
  {
    size_ = sizeof(SAniManipBinding);
    scfa::RType::Init();
    version_ = 2;
    Finish();
  }

  scfa::RType* preregister_SAniManipBindingTypeInfo()
  {
    SAniManipBindingTypeInfo* const typeInfo = AcquireSAniManipBindingTypeInfo();
    scfa::PreRegisterRType(typeid(SAniManipBinding), typeInfo);
    SAniManipBinding::sType = typeInfo;
    return typeInfo;
  }

  void register_SAniManipBindingTypeInfo()
  {
    (void)preregister_SAniManipBindingTypeInfo();
  }

} // namespace moho

namespace scfa
{
  RFastVectorType<moho::SAniManipBinding>::~RFastVectorType() = default;

  /**
   * Builds `fastvector<SAniManipBinding>` once and returns it.
   */
  const char* RFastVectorType<moho::SAniManipBinding>::GetName() const
  {
    static const fa::string sName =
      scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::SAniManipBinding>()->GetName());
    return sName.c_str();
  }

  fa::string RFastVectorType<moho::SAniManipBinding>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  const scfa::RIndexed* RFastVectorType<moho::SAniManipBinding>::IsIndexed() const
  {
    return this;
  }

  void RFastVectorType<moho::SAniManipBinding>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::SAniManipBinding>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorSAniManipBinding;
    serSaveFunc_ = &SaveFastVectorSAniManipBinding;
  }

  /**
   * Returns a reflected reference to one animation binding.
   */
  scfa::RRef RFastVectorType<moho::SAniManipBinding>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<moho::SAniManipBinding>();
    out.mObj = nullptr;
    if (!obj || ind < 0) {
      return out;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAniManipBinding>*>(obj);
    if (vec.Data() == nullptr || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return out;
    }

    out.mObj = vec.Data() + ind;
    return out;
  }

  /**
   * Returns the number of live animation bindings.
   */
  size_t RFastVectorType<moho::SAniManipBinding>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAniManipBinding>*>(obj);
    if (vec.Data() == nullptr) {
      return 0u;
    }

    return vec.size();
  }

  /**
   * Resizes animation bindings while preserving inline storage ownership.
   */
  void RFastVectorType<moho::SAniManipBinding>::SetCount(
    void* obj,
    const int count
  ) const
  {
    if (!obj || count < 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAniManipBinding>*>(obj);
    moho::SAniManipBinding fill{};
    vec.resize(static_cast<std::size_t>(count), fill);
  }
} // namespace scfa

namespace moho
{
  scfa::RType* preregister_FastVectorSAniManipBindingType()
  {
    FastVectorSAniManipBindingType* const typeInfo = AcquireFastVectorSAniManipBindingType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<SAniManipBinding>), typeInfo);
    return typeInfo;
  }

  void register_FastVectorSAniManipBindingType()
  {
    (void)preregister_FastVectorSAniManipBindingType();
  }
} // namespace moho

namespace
{
  struct SAniManipBindingReflectionBootstrap
  {
    SAniManipBindingReflectionBootstrap()
    {
      moho::register_SAniManipBindingTypeInfo();
      moho::register_FastVectorSAniManipBindingType();
    }
  };

  [[maybe_unused]] SAniManipBindingReflectionBootstrap gSAniManipBindingReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SAniManipBindingTypeInfo_c664d9,
  moho::preregister_SAniManipBindingTypeInfo
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorSAniManipBindingType_c664d9,
  moho::preregister_FastVectorSAniManipBindingType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorSAniManipBindingType_c664d9,
  moho::register_FastVectorSAniManipBindingType
)

namespace moho
{
  /**
   * Deserializes one `SAniManipBinding` payload (one `int` bone index plus a pair of `ushort`/`short` halves combined
   * into the 32-bit flag word).
   */
  void SAniManipBinding::MemberDeserialize(
    scfa::ReadArchive* const archive,
    const int version,
    const scfa::RRef&
  )
  {
    if (version < 2) {
      moho::CAniPose* discardedAniPose = nullptr;
      const scfa::RRef nullOwner{};
      archive->ReadPointer(&discardedAniPose, &nullOwner);
    }

    archive->ReadInt(&mBoneIndex);
    unsigned short lowFlags = 0;
    short highFlags = 0;
    archive->ReadUShort(&lowFlags);
    archive->ReadShort(&highFlags);

    const std::uint32_t combined =
      static_cast<std::uint32_t>(lowFlags) | (static_cast<std::uint32_t>(static_cast<std::uint16_t>(highFlags)) << 16);
    mFlags = static_cast<std::int32_t>(combined);
  }

  /**
   * Serializes one `SAniManipBinding`, preserving the version-1 raw-pointer
   * compatibility lane when older archive versions are requested.
   */
  void SAniManipBinding::MemberSerialize(
    scfa::WriteArchive* const archive,
    const int version,
    const scfa::RRef&
  ) const
  {
    if (version < 2) {
      const scfa::RRef nullRef{};
      const scfa::RRef nullOwner{};
      scfa::WriteRawPointer(archive, nullRef, scfa::TrackedPointerState::Unowned, nullOwner);
    }

    archive->WriteInt(mBoneIndex);
    const std::uint32_t rawFlags = static_cast<std::uint32_t>(mFlags);
    archive->WriteUShort(static_cast<unsigned short>(rawFlags & 0xFFFFu));
    archive->WriteShort(static_cast<short>((rawFlags >> 16) & 0xFFFFu));
  }
} // namespace moho

namespace moho
{
  struct SAniManipBindingSerializer : scfa::SerSaveLoadHelper<SAniManipBinding>
  {};
} // namespace moho

namespace
{
  moho::SAniManipBindingSerializer gSAniManipBindingSerializer;
} // namespace
