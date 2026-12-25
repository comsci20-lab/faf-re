// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/containers/FastVectorUIntReflection.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"
#include "moho/ai/CAiFormationInstance.h"
#include "moho/entity/SSTIEntityVariableData.h"
#include "moho/sim/SOCellPos.h"
#include "moho/unit/core/Unit.h"
#include "moho/math/Vector3.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  template <>
  class RFastVectorType<float> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;
    /**
     * Returns base lexical text plus reflected vector size for one
     * `fastvector<float>` instance.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    /**
     * Returns this indexed-interface lane for `fastvector<float>` reflection.
     */
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    /**
     * Configures reflected element size/version and binds float fastvector
     * serializer callbacks.
     */
    void Init() override;
    /**
     * Builds one reflected element reference for `fastvector<float>[ind]`.
     */
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    /**
     * Returns runtime element count for one reflected `fastvector<float>`.
     */
    size_t GetCount(void* obj) const override;
    /**
     * Resizes one reflected `fastvector<float>` and zero-fills new lanes.
     */
    void SetCount(void* obj, int count) const override;
  };

  /**
   * Reflection/indexing adapter for
   * `scfa::fastvector<moho::SSTIEntityAttachInfo>`. The element is a bare 4-byte
   * entity id, so `GetCount` divides the byte span by 4 with a shift rather
   * than a reciprocal multiply.
   */
  template <>
  class RFastVectorType<moho::SSTIEntityAttachInfo> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::UnitWeaponInfo>`.
   * `sizeof(UnitWeaponInfo)` is 0x98, so `GetCount` divides the byte span by
   * 152 through the compiler's reciprocal-multiply sequence.
   */
  template <>
  class RFastVectorType<moho::UnitWeaponInfo> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::SOffsetInfo>`.
   * `moho::SOffsetInfo` (CAiFormationInstance.h) is one formation group; it is
   * 0x4C bytes, so `GetCount` divides the byte span by 76.
   */
  template <>
  class RFastVectorType<moho::SOffsetInfo> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::SAssignedLocInfo>`.
   * The element (`SAssignedLocInfo`, CAiFormationInstance.h) is a
   * trivially-copyable 0x10-byte POD (2D position + footprint size + layer), so
   * `GetCount` divides the byte span by 16 with a shift.
   */
  template <>
  class RFastVectorType<moho::SAssignedLocInfo> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  template <>
  class RFastVectorType<fa::string> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;
    /**
     * Returns base lexical text plus reflected vector size for one
     * `fastvector<fa::string>` instance.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    /**
     * Returns this indexed-interface lane for `fastvector<fa::string>`
     * reflection.
     */
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    /**
     * Configures reflected element size/version and binds string fastvector
     * serializer callbacks.
     */
    void Init() override;
    /**
     * Builds one reflected element reference for
     * `fastvector<fa::string>[ind]`.
     */
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    /**
     * Returns runtime element count for one reflected
     * `fastvector<fa::string>`.
     */
    size_t GetCount(void* obj) const override;
    /**
     * Resizes one reflected `fastvector<fa::string>` and default-fills new
     * lanes with empty strings.
     */
    void SetCount(void* obj, int count) const override;
  };

  template <>
  class RFastVectorType<moho::math::Vector3f> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;

    [[nodiscard]] const char* GetName() const override;
    /**
     * Returns base lexical text plus reflected vector size for one
     * `fastvector<moho::math::Vector3f>` instance.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    void Init() override;
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    size_t GetCount(void* obj) const override;
    /**
     * Resizes one reflected `fastvector<moho::math::Vector3f>` lane and zero-fills
     * appended elements.
     */
    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace
{

  /**
   * Reads vector count and serialized uint lanes into reflected fastvector storage.
   */
  void LoadFastVectorUInt(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    const unsigned int fill = 0;
    scfa::FastVectorUIntResize(&fill, count, storage);

    auto& elements = *static_cast<scfa::core::FastVectorInline<unsigned int>*>(storage);
    for (unsigned int i = 0; i < count; ++i) {
      archive->ReadUInt(elements.Data() + (i));
    }
  }

  /**
   * Writes vector count and serialized uint lanes from reflected fastvector storage.
   */
  void SaveFastVectorUInt(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const auto& elements = *static_cast<const scfa::core::FastVectorInline<unsigned int>*>(storage);
    const unsigned int count = elements.Data() ? static_cast<unsigned int>(elements.Size()) : 0u;
    archive->WriteUInt(count);
    for (unsigned int i = 0; i < count; ++i) {
      archive->WriteUInt(elements.Data()[i]);
    }
  }

  [[nodiscard]] scfa::RFastVectorType<unsigned int>* AcquireFastVectorUIntType()
  {
    static scfa::RFastVectorType<unsigned int> sInstance;
    return &sInstance;
  }

  using FastVectorFloatType = scfa::RFastVectorType<float>;

  /**
   * Acquires startup-owned storage for `RFastVectorType<float>`.
   */
  [[nodiscard]] FastVectorFloatType* AcquireFastVectorFloatType()
  {
    static FastVectorFloatType sInstance;
    return &sInstance;
  }

  using FastVectorSSTIEntityAttachInfoType = scfa::RFastVectorType<moho::SSTIEntityAttachInfo>;
  using FastVectorUnitWeaponInfoType = scfa::RFastVectorType<moho::UnitWeaponInfo>;

  [[nodiscard]] FastVectorSSTIEntityAttachInfoType* AcquireFastVectorSSTIEntityAttachInfoType()
  {
    static FastVectorSSTIEntityAttachInfoType sInstance;
    return &sInstance;
  }

  [[nodiscard]] FastVectorUnitWeaponInfoType* AcquireFastVectorUnitWeaponInfoType()
  {
    static FastVectorUnitWeaponInfoType sInstance;
    return &sInstance;
  }

  using FastVectorSOffsetInfoType = scfa::RFastVectorType<moho::SOffsetInfo>;
  using FastVectorSAssignedLocInfoType = scfa::RFastVectorType<moho::SAssignedLocInfo>;

  [[nodiscard]] FastVectorSOffsetInfoType* AcquireFastVectorSOffsetInfoType()
  {
    static FastVectorSOffsetInfoType sInstance;
    return &sInstance;
  }

  [[nodiscard]] FastVectorSAssignedLocInfoType* AcquireFastVectorSAssignedLocInfoType()
  {
    static FastVectorSAssignedLocInfoType sInstance;
    return &sInstance;
  }

  /**
   * Resizes one runtime `fastvector<float>` lane to `newSize`, truncating or
   * appending `*fillValue` as needed.
   */
  [[nodiscard]] unsigned int FastVectorFloatResize(
    const float* fillValue,
    const unsigned int newSize,
    void* objectStorage
  )
  {
    auto& elements = *static_cast<scfa::core::FastVectorInline<float>*>(objectStorage);
    elements.resize(newSize, *fillValue);
    return static_cast<unsigned int>(elements.Size());
  }

  /**
   * Loads one reflected `fastvector<float>` payload from archive count + lanes.
   */
  void LoadFastVectorFloat(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    const float fill = 0.0f;
    (void)FastVectorFloatResize(&fill, count, storage);

    auto& elements = *static_cast<scfa::core::FastVectorInline<float>*>(storage);
    for (unsigned int i = 0; i < count; ++i) {
      archive->ReadFloat(elements.Data() + (i));
    }
  }

  /**
   * Saves one reflected `fastvector<float>` payload as archive count + lanes.
   */
  void SaveFastVectorFloat(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const auto& elements = *static_cast<const scfa::core::FastVectorInline<float>*>(storage);
    const unsigned int count = elements.Data() ? static_cast<unsigned int>(elements.Size()) : 0u;
    archive->WriteUInt(count);
    for (unsigned int i = 0; i < count; ++i) {
      archive->WriteFloat(elements.Data()[i]);
    }
  }

  using FastVectorStringType = scfa::RFastVectorType<fa::string>;

  [[nodiscard]] FastVectorStringType* AcquireFastVectorStringType()
  {
    static FastVectorStringType sInstance;
    return &sInstance;
  }

  void FastVectorStringResize(
    const fa::string* fillValue,
    const unsigned int newSize,
    void* objectStorage
  )
  {
    auto& elements = *static_cast<scfa::core::FastVectorInline<fa::string>*>(objectStorage);
    elements.resize(newSize, *fillValue);
  }

  /**
   * Loads one reflected `fastvector<fa::string>` payload from archive count
   * + lanes.
   */
  void LoadFastVectorString(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    const fa::string fill{};
    FastVectorStringResize(&fill, count, storage);

    auto& elements = *static_cast<scfa::core::FastVectorInline<fa::string>*>(storage);
    for (unsigned int i = 0; i < count; ++i) {
      archive->ReadString(elements.Data() + (i));
    }
  }

  /**
   * Saves one reflected `fastvector<fa::string>` payload as archive count +
   * lanes.
   */
  void SaveFastVectorString(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef*
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const auto& elements = *static_cast<const scfa::core::FastVectorInline<fa::string>*>(storage);
    const unsigned int count = elements.Data() ? static_cast<unsigned int>(elements.Size()) : 0u;
    archive->WriteUInt(count);
    for (unsigned int i = 0; i < count; ++i) {
      archive->WriteString(const_cast<fa::string*>(elements.Data() + (i)));
    }
  }

  using FastVectorVector3fType = scfa::RFastVectorType<moho::math::Vector3f>;

  [[nodiscard]] FastVectorVector3fType* AcquireFastVectorVector3fType()
  {
    static FastVectorVector3fType sInstance;
    return &sInstance;
  }

  // NOTE: CachedEntIdType() (the `moho::EntId::sType`-equivalent name-keyed
  // RType cache) and the `RFastVectorType<moho::EntId>` SerLoad/SerSave
  // callbacks that used it now live in FastVectorEntIdReflection.cpp, next to
  // the class they serve.

  // NOTE: CachedSOCellPosType() (the `moho::SOCellPos::sType` cache) and the
  // `RFastVectorType<moho::SOCellPos>` SerLoad/SerSave callbacks that used it
  // now live in FastVectorSOCellPosReflection.cpp, next to the class they
  // serve.

  /**
   * `SSTIEntityAttachInfo` is a bare 4-byte entity id, so a freshly grown lane
   * is stamped "no entity" rather than zeroed -- id 0 is a legal entity.
   */
  constexpr std::int32_t kInvalidAttachedEntityId = static_cast<std::int32_t>(0xF0000000u);

  [[nodiscard]] scfa::RType* CachedUnitWeaponInfoType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::RTypeOf<moho::UnitWeaponInfo>();
    }
    return cached;
  }

  /**
   * `RIndexed::SetCount` slot of the `fastvector<UnitWeaponInfo>` reflection descriptor. Default-constructs one
   * prototype, resizes the reflected vector to `count`.
   */
  void SetFastVectorUnitWeaponInfoCount(
    void* const vector,
    const int count
  )
  {
    moho::UnitWeaponInfo fill;
    static_cast<scfa::core::FastVectorInline<moho::UnitWeaponInfo>*>(vector)->resize(
      static_cast<unsigned int>(count), fill
    );
  }

  void FastVectorVector3fResize(
    const moho::math::Vector3f* fillValue,
    const unsigned int newSize,
    void* objectStorage
  )
  {
    auto& elements = *static_cast<scfa::core::FastVectorInline<moho::math::Vector3f>*>(objectStorage);
    elements.resize(newSize, *fillValue);
  }

  /**
   * Reads serialized count for one reflected `fastvector<moho::math::Vector3f>`, resizes backing storage with zeroed
   * fill lanes, then deserializes each element through `ReadArchive::Read`.
   */
  void LoadFastVectorVector3f(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    const moho::math::Vector3f fill{};
    FastVectorVector3fResize(&fill, count, storage);

    auto& elements = *static_cast<scfa::core::FastVectorInline<moho::math::Vector3f>*>(storage);
    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3f>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(vector3Type, elements.Data() + (i), owner);
    }
  }

  /**
   * Reads count for one reflected `fastvector<moho::SSTIEntityAttachInfo>`, resizes with invalid-id sentinel fill
   * (`0xF0000000`), then deserializes each lane through `ReadArchive::Read`.
   */
  void LoadFastVectorSSTIEntityAttachInfo(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    moho::SSTIEntityAttachInfo fill{};
    fill.mAttachedEntityId = kInvalidAttachedEntityId;
    auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>*>(storage);
    elements.resize(count, fill);

    scfa::RType* const attachInfoType = scfa::RTypeOf<moho::SSTIEntityAttachInfo>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(attachInfoType, elements.Data() + (i), owner);
    }
  }

  /**
   * Writes one reflected `fastvector<moho::math::Vector3f>` payload as archive count
   * plus per-lane `WriteArchive::Write` serialization.
   */
  void SaveFastVectorVector3f(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::math::Vector3f>*>(storage);
    const unsigned int count = elements.Data() ? static_cast<unsigned int>(elements.Size()) : 0u;
    archive->WriteUInt(count);

    scfa::RType* const vector3Type = scfa::RTypeOf<moho::math::Vector3f>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(vector3Type, elements.Data() + (i), owner);
    }
  }

  /**
   * Writes one reflected `fastvector<moho::SSTIEntityAttachInfo>` payload as
   * archive count plus per-lane reflected attach-info serialization.
   */
  void SaveFastVectorSSTIEntityAttachInfo(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>*>(storage);
    const unsigned int count = elements.Data() ? static_cast<unsigned int>(elements.Size()) : 0u;
    archive->WriteUInt(count);

    scfa::RType* const attachInfoType = scfa::RTypeOf<moho::SSTIEntityAttachInfo>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(attachInfoType, elements.Data() + (i), owner);
    }
  }

  /**
   * Reads the serialized lane count, grows the reflected `fastvector<UnitWeaponInfo>` to that count -- copy-filling
   * appended lanes from a freshly default-constructed prototype.
   */
  void LoadFastVectorUnitWeaponInfo(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const storage = objectPtr;
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(storage != nullptr);
    if (!archive || !storage) {
      return;
    }

    unsigned int count = 0;
    archive->ReadCount(&count);

    {
      moho::UnitWeaponInfo fill;
      static_cast<scfa::core::FastVectorInline<moho::UnitWeaponInfo>*>(storage)->resize(count, fill);
    }

    scfa::RType* const weaponInfoType = CachedUnitWeaponInfoType();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    auto& elements = *static_cast<scfa::core::FastVectorInline<moho::UnitWeaponInfo>*>(storage);
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(weaponInfoType, elements.Data() + (i), owner);
    }
  }
} // namespace

scfa::RType* scfa::ResolveFastVectorUIntType()
{
  return scfa::LookupRType(typeid(scfa::fastvector<unsigned int>));
}

/**
 * Constructs the `fastvector<unsigned int>` reflection descriptor.
 */
void scfa::register_RFastVectorType_uint()
{
  (void)AcquireFastVectorUIntType();
}

/**
 * Resizes reflected dword-array fastvector storage and fills newly appended
 * lanes with `*fillValue`.
 */
void scfa::FastVectorUIntResize(
  const unsigned int* fillValue,
  const unsigned int newSize,
  void* objectStorage
)
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<unsigned int>*>(objectStorage);
  elements.resize(newSize, *fillValue);
}

/**
 * Resizes reflected `moho::SOCellPos` fastvector storage and fills newly
 * appended lanes with `*fillValue`.
 */
void scfa::FastVectorSOCellPosResize(
  const moho::SOCellPos* fillValue,
  const unsigned int newSize,
  void* objectStorage
)
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SOCellPos>*>(objectStorage);
  elements.resize(newSize, *fillValue);
}

scfa::RFastVectorType<unsigned int>::RFastVectorType()
  : scfa::RType()
  , scfa::RIndexed()
{
  scfa::PreRegisterRType(typeid(scfa::fastvector<unsigned int>), this);
}

scfa::RFastVectorType<unsigned int>::~RFastVectorType() = default;

/**
 * Builds `fastvector<unsigned int>` once and returns it.
 */
const char* scfa::RFastVectorType<unsigned int>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<unsigned int>()->GetName());
  return sName.c_str();
}

fa::string scfa::RFastVectorType<unsigned int>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<unsigned int>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<unsigned int>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<unsigned int>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorUInt;
  serSaveFunc_ = &SaveFastVectorUInt;
}

scfa::RRef scfa::RFastVectorType<unsigned int>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  SCFA_ASSERT(ind >= 0);
  SCFA_ASSERT(obj != nullptr);
  if (!obj) {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<unsigned int>();
    out.mObj = nullptr;
    return out;
  }

  auto& elements = *static_cast<scfa::core::FastVectorInline<unsigned int>*>(obj);
  SCFA_ASSERT(elements.Data() != nullptr);
  SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));

  scfa::RRef out{};
  out.mType = scfa::RTypeOf<unsigned int>();
  if (ind < 0 || !elements.Data() || static_cast<std::size_t>(ind) >= GetCount(obj)) {
    out.mObj = nullptr;
    return out;
  }

  out.mObj = elements.Data() + (static_cast<std::size_t>(ind));
  return out;
}

size_t scfa::RFastVectorType<unsigned int>::GetCount(
  void* obj
) const
{
  if (!obj) {
    return 0u;
  }

  const auto& elements = *static_cast<const scfa::core::FastVectorInline<unsigned int>*>(obj);
  if (!elements.Data()) {
    return 0u;
  }
  return elements.Size();
}

void scfa::RFastVectorType<unsigned int>::SetCount(
  void* obj,
  const int count
) const
{
  SCFA_ASSERT(obj != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!obj || count < 0) {
    return;
  }

  const unsigned int fill = 0;
  scfa::FastVectorUIntResize(&fill, static_cast<unsigned int>(count), obj);
}

/**
 * Constructs and preregisters startup RTTI descriptor for `scfa::fastvector<float>`.
 */
namespace scfa
{
  scfa::RType* preregister_FastVectorFloatType()
  {
    FastVectorFloatType* const type = AcquireFastVectorFloatType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<float>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters `scfa::fastvector<float>` and installs
   * process-exit teardown through `atexit`.
   */
  void register_FastVectorFloatType()
  {
    (void)preregister_FastVectorFloatType();
  }
} // namespace scfa

scfa::RFastVectorType<float>::~RFastVectorType() = default;

/**
 * Builds `fastvector<float>` once and returns it.
 */
const char* scfa::RFastVectorType<float>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<float>()->GetName());
  return sName.c_str();
}

/**
 * Returns base lexical text plus reflected vector size for one
 * `fastvector<float>` instance.
 */
fa::string scfa::RFastVectorType<float>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

/**
 * Returns this indexed-interface lane for `fastvector<float>` reflection.
 */
const scfa::RIndexed* scfa::RFastVectorType<float>::IsIndexed() const
{
  return this;
}

/**
 * Configures reflected element size/version and binds float fastvector
 * serializer callbacks.
 */
void scfa::RFastVectorType<float>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<float>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorFloat;
  serSaveFunc_ = &SaveFastVectorFloat;
}

/**
 * Builds one reflected element reference for `fastvector<float>[ind]`.
 */
scfa::RRef scfa::RFastVectorType<float>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  SCFA_ASSERT(ind >= 0);
  SCFA_ASSERT(obj != nullptr);
  if (!obj) {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<float>();
    out.mObj = nullptr;
    return out;
  }

  auto& elements = *static_cast<scfa::core::FastVectorInline<float>*>(obj);
  SCFA_ASSERT(elements.Data() != nullptr);
  SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));

  scfa::RRef out{};
  out.mType = scfa::RTypeOf<float>();
  if (ind < 0 || !elements.Data() || static_cast<std::size_t>(ind) >= GetCount(obj)) {
    out.mObj = nullptr;
    return out;
  }

  out.mObj = elements.Data() + (static_cast<std::size_t>(ind));
  return out;
}

/**
 * Returns runtime element count for one reflected `fastvector<float>`.
 */
size_t scfa::RFastVectorType<float>::GetCount(
  void* obj
) const
{
  if (!obj) {
    return 0u;
  }

  const auto& elements = *static_cast<const scfa::core::FastVectorInline<float>*>(obj);
  if (!elements.Data()) {
    return 0u;
  }
  return elements.Size();
}

/**
 * Resizes one reflected `fastvector<float>` and zero-fills new lanes.
 */
void scfa::RFastVectorType<float>::SetCount(
  void* obj,
  const int count
) const
{
  SCFA_ASSERT(obj != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!obj || count < 0) {
    return;
  }

  const float fill = 0.0f;
  (void)FastVectorFloatResize(&fill, static_cast<unsigned int>(count), obj);
}

// ---------------------------------------------------------------------------
// scfa::RFastVectorType<moho::SSTIEntityAttachInfo>

namespace scfa
{
  /**
   * Constructs the static `RFastVectorType<moho::SSTIEntityAttachInfo>` descriptor in place -- and preregisters it
   * under `typeid(scfa::fastvector<moho::SSTIEntityAttachInfo>)`.
   */
  scfa::RType* preregister_FastVectorSSTIEntityAttachInfoType()
  {
    FastVectorSSTIEntityAttachInfoType* const type = AcquireFastVectorSSTIEntityAttachInfoType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::SSTIEntityAttachInfo>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters
   * `scfa::fastvector<moho::SSTIEntityAttachInfo>`.
   */
  void register_FastVectorSSTIEntityAttachInfoType()
  {
    (void)preregister_FastVectorSSTIEntityAttachInfoType();
  }
} // namespace scfa

scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::~RFastVectorType() = default;

/**
 * Builds `fastvector<SSTIEntityAttachInfo>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::GetName() const
{
  static const fa::string sName =
    scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::SSTIEntityAttachInfo>()->GetName());
  return sName.c_str();
}

/**
 * Renders `"<base RType lexical>, size=<count>"`.
 */
fa::string scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorSSTIEntityAttachInfo;
  serSaveFunc_ = &SaveFastVectorSSTIEntityAttachInfo;
}

/**
 * Builds one reflected element reference for `fastvector<SSTIEntityAttachInfo>[ind]`. Element stride is 4 bytes, so
 * none is added here.
 */
scfa::RRef scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>*>(obj);
  scfa::RRef out{};
  out = scfa::MakeRRef<moho::SSTIEntityAttachInfo>(elements.Data() + (static_cast<std::size_t>(ind)));
  return out;
}

/**
 * Returns the lane count as `(end - begin) >> 2` -- a shift rather than a
 * reciprocal multiply, because `sizeof(SSTIEntityAttachInfo)` is 4.
 */
size_t scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::GetCount(
  void* obj
) const
{
  const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>*>(obj);
  return elements.Size();
}

/**
 * Resizes the reflected lane, stamping appended entries with the invalid-EntId
 * sentinel rather than zero -- entity id 0 is a legal id.
 */
void scfa::RFastVectorType<moho::SSTIEntityAttachInfo>::SetCount(
  void* obj,
  const int count
) const
{
  moho::SSTIEntityAttachInfo fill{};
  fill.mAttachedEntityId = kInvalidAttachedEntityId;
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SSTIEntityAttachInfo>*>(obj);
  elements.resize(static_cast<unsigned int>(count), fill);
}

// ---------------------------------------------------------------------------
// scfa::RFastVectorType<moho::UnitWeaponInfo>

namespace scfa
{
  /**
   * Constructs the static `RFastVectorType<moho::UnitWeaponInfo>` descriptor in place -- and preregisters it under
   * `typeid(scfa::fastvector<moho::UnitWeaponInfo>)` before returning it.
   */
  scfa::RType* preregister_FastVectorUnitWeaponInfoType()
  {
    FastVectorUnitWeaponInfoType* const type = AcquireFastVectorUnitWeaponInfoType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::UnitWeaponInfo>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters `scfa::fastvector<moho::UnitWeaponInfo>`.
   */
  void register_FastVectorUnitWeaponInfoType()
  {
    (void)preregister_FastVectorUnitWeaponInfoType();
  }
} // namespace scfa

scfa::RFastVectorType<moho::UnitWeaponInfo>::~RFastVectorType() = default;

/**
 * Builds `fastvector<UnitWeaponInfo>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::UnitWeaponInfo>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", CachedUnitWeaponInfoType()->GetName());
  return sName.c_str();
}

/**
 * Renders `"<base RType lexical>, size=<count>"`.
 */
fa::string scfa::RFastVectorType<moho::UnitWeaponInfo>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::UnitWeaponInfo>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::UnitWeaponInfo>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::UnitWeaponInfo>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorUnitWeaponInfo;
  serSaveFunc_ = &scfa::SaveFastVectorUnitWeaponInfo;
}

/**
 * Builds one reflected element reference for `fastvector<UnitWeaponInfo>[ind]`.
 * Element stride is 0x98, matching `sizeof(UnitWeaponInfo)`.
 */
scfa::RRef scfa::RFastVectorType<moho::UnitWeaponInfo>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::UnitWeaponInfo>*>(obj);
  scfa::RRef out{};
  scfa::RRef_UnitWeaponInfo(&out, elements.Data() + (static_cast<std::size_t>(ind)));
  return out;
}

/**
 * Returns the lane count as `(end - begin) / 0x98`.
 */
size_t scfa::RFastVectorType<moho::UnitWeaponInfo>::GetCount(
  void* obj
) const
{
  const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::UnitWeaponInfo>*>(obj);
  return elements.Size();
}

void scfa::RFastVectorType<moho::UnitWeaponInfo>::SetCount(
  void* obj,
  const int count
) const
{
  SetFastVectorUnitWeaponInfoCount(obj, count);
}

// ---------------------------------------------------------------------------
// scfa::RFastVectorType<moho::SOffsetInfo>
//
// The SetCount/SerLoad/SerSave bodies live in CAiFormationInstance.cpp
// (as `moho::SetFastVectorSOffsetInfoCount`/`moho::LoadFastVectorSOffsetInfo`/
// `moho::SaveFastVectorSOffsetInfo`) beside the `SOffsetInfo` element type
// they resize and serialize.
// ---------------------------------------------------------------------------

namespace scfa
{
  /**
   * Constructs the static `RFastVectorType<moho::SOffsetInfo>` descriptor in place -- and preregisters it under
   * `typeid(scfa::fastvector<moho::SOffsetInfo>)`.
   */
  scfa::RType* preregister_FastVectorSOffsetInfoType()
  {
    FastVectorSOffsetInfoType* const type = AcquireFastVectorSOffsetInfoType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::SOffsetInfo>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters `scfa::fastvector<moho::SOffsetInfo>`.
   */
  void register_FastVectorSOffsetInfoType()
  {
    (void)preregister_FastVectorSOffsetInfoType();
  }
} // namespace scfa

scfa::RFastVectorType<moho::SOffsetInfo>::~RFastVectorType() = default;

/**
 * Builds `fastvector<SOffsetInfo>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::SOffsetInfo>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::SOffsetInfo>()->GetName());
  return sName.c_str();
}

/**
 * Renders `"<base RType lexical>, size=<count>"`.
 */
fa::string scfa::RFastVectorType<moho::SOffsetInfo>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::SOffsetInfo>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::SOffsetInfo>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::SOffsetInfo>);
  version_ = 1;
  serLoadFunc_ = &moho::LoadFastVectorSOffsetInfo;
  serSaveFunc_ = &moho::SaveFastVectorSOffsetInfo;
}

/**
 * Builds one reflected element reference for `fastvector<SOffsetInfo>[ind]`.
 * Element stride is 0x4C, matching `sizeof(SOffsetInfo)`.
 */
scfa::RRef scfa::RFastVectorType<moho::SOffsetInfo>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SOffsetInfo>*>(obj);
  scfa::RRef out{};
  scfa::RRef_SOffsetInfo(&out, elements.Data() + (static_cast<std::size_t>(ind)));
  return out;
}

/**
 * Returns the lane count as `(end - begin) / 76`, matching `sizeof(SOffsetInfo)`.
 */
size_t scfa::RFastVectorType<moho::SOffsetInfo>::GetCount(
  void* obj
) const
{
  const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::SOffsetInfo>*>(obj);
  return elements.Size();
}

void scfa::RFastVectorType<moho::SOffsetInfo>::SetCount(
  void* obj,
  const int count
) const
{
  moho::SetFastVectorSOffsetInfoCount(obj, count);
}

// ---------------------------------------------------------------------------
// scfa::RFastVectorType<moho::SAssignedLocInfo>
//
// The SetCount/SerLoad/SerSave bodies live in CAiFormationInstance.cpp for
// symmetry with `SOffsetInfo`'s, even though `SAssignedLocInfo` is a plain
// POD (no lane-entry-specific dependency); this keeps every fastvector
// callback for the formation-lane subsystem's element types in one place.
// ---------------------------------------------------------------------------

namespace scfa
{
  /**
   * Constructs the static `RFastVectorType<moho::SAssignedLocInfo>` descriptor in place -- and preregisters it under
   * `typeid(scfa::fastvector<moho::SAssignedLocInfo>)`.
   */
  scfa::RType* preregister_FastVectorSAssignedLocInfoType()
  {
    FastVectorSAssignedLocInfoType* const type = AcquireFastVectorSAssignedLocInfoType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::SAssignedLocInfo>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters
   * `scfa::fastvector<moho::SAssignedLocInfo>`.
   */
  void register_FastVectorSAssignedLocInfoType()
  {
    (void)preregister_FastVectorSAssignedLocInfoType();
  }
} // namespace scfa

scfa::RFastVectorType<moho::SAssignedLocInfo>::~RFastVectorType() = default;

/**
 * Builds `fastvector<SAssignedLocInfo>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::SAssignedLocInfo>::GetName() const
{
  static const fa::string sName =
    scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::SAssignedLocInfo>()->GetName());
  return sName.c_str();
}

fa::string scfa::RFastVectorType<moho::SAssignedLocInfo>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::SAssignedLocInfo>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::SAssignedLocInfo>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::SAssignedLocInfo>);
  version_ = 1;
  serLoadFunc_ = &moho::LoadFastVectorSAssignedLocInfo;
  serSaveFunc_ = &moho::SaveFastVectorSAssignedLocInfo;
}

/**
 * Builds one reflected element reference for `fastvector<SAssignedLocInfo>[ind]`.
 * Element stride is 0x10, matching `sizeof(SAssignedLocInfo)`.
 */
scfa::RRef scfa::RFastVectorType<moho::SAssignedLocInfo>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::SAssignedLocInfo>*>(obj);
  scfa::RRef out{};
  scfa::RRef_SAssignedLocInfo(&out, elements.Data() + (static_cast<std::size_t>(ind)));
  return out;
}

/**
 * Returns the lane count as `(end - begin) >> 4` -- a shift rather than a
 * reciprocal multiply, because `sizeof(SAssignedLocInfo)` is 16.
 */
size_t scfa::RFastVectorType<moho::SAssignedLocInfo>::GetCount(
  void* obj
) const
{
  const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::SAssignedLocInfo>*>(obj);
  return elements.Size();
}

void scfa::RFastVectorType<moho::SAssignedLocInfo>::SetCount(
  void* obj,
  const int count
) const
{
  moho::SetFastVectorSAssignedLocInfoCount(obj, count);
}

/**
 * Constructs and preregisters startup RTTI descriptor for `scfa::fastvector<fa::string>`.
 */
namespace scfa
{
  scfa::RType* preregister_FastVectorStringType()
  {
    FastVectorStringType* const type = AcquireFastVectorStringType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<fa::string>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters `scfa::fastvector<fa::string>` and installs
   * process-exit teardown through `atexit`.
   */
  void register_FastVectorStringType()
  {
    (void)preregister_FastVectorStringType();
  }
} // namespace scfa

scfa::RFastVectorType<fa::string>::~RFastVectorType() = default;

/**
 * Builds `fastvector<std::string>` once and returns it.
 */
const char* scfa::RFastVectorType<fa::string>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<fa::string>()->GetName());
  return sName.c_str();
}

/**
 * Returns base lexical text plus reflected vector size for one
 * `fastvector<fa::string>` instance.
 */
fa::string scfa::RFastVectorType<fa::string>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

/**
 * Returns this indexed-interface lane for `fastvector<fa::string>`
 * reflection.
 */
const scfa::RIndexed* scfa::RFastVectorType<fa::string>::IsIndexed() const
{
  return this;
}

/**
 * Configures reflected element size/version and binds string fastvector
 * serializer callbacks.
 */
void scfa::RFastVectorType<fa::string>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<fa::string>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorString;
  serSaveFunc_ = &SaveFastVectorString;
}

/**
 * Builds one reflected element reference for `fastvector<fa::string>[ind]`.
 */
scfa::RRef scfa::RFastVectorType<fa::string>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  SCFA_ASSERT(ind >= 0);
  SCFA_ASSERT(obj != nullptr);
  if (!obj) {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<fa::string>();
    out.mObj = nullptr;
    return out;
  }

  auto& elements = *static_cast<scfa::core::FastVectorInline<fa::string>*>(obj);
  SCFA_ASSERT(elements.Data() != nullptr);
  SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));

  scfa::RRef out{};
  out.mType = scfa::RTypeOf<fa::string>();
  if (ind < 0 || !elements.Data() || static_cast<std::size_t>(ind) >= GetCount(obj)) {
    out.mObj = nullptr;
    return out;
  }

  out.mObj = elements.Data() + (static_cast<std::size_t>(ind));
  return out;
}

/**
 * Returns runtime element count for one reflected
 * `fastvector<fa::string>`.
 */
size_t scfa::RFastVectorType<fa::string>::GetCount(
  void* obj
) const
{
  if (!obj) {
    return 0u;
  }

  const auto& elements = *static_cast<const scfa::core::FastVectorInline<fa::string>*>(obj);
  if (!elements.Data()) {
    return 0u;
  }
  return elements.Size();
}

/**
 * Resizes one reflected `fastvector<fa::string>` and default-fills new
 * lanes with empty strings.
 */
void scfa::RFastVectorType<fa::string>::SetCount(
  void* obj,
  const int count
) const
{
  SCFA_ASSERT(obj != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!obj || count < 0) {
    return;
  }

  const fa::string fill{};
  FastVectorStringResize(&fill, static_cast<unsigned int>(count), obj);
}

namespace scfa
{
  /**
   * Constructs and preregisters startup RTTI descriptor for
   * `scfa::fastvector<moho::math::Vector3<float>>`.
   */
  scfa::RType* preregister_FastVectorVector3fType()
  {
    FastVectorVector3fType* const type = AcquireFastVectorVector3fType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::math::Vector3f>), type);
    return type;
  }

  /**
   * Startup wrapper that preregisters `scfa::fastvector<moho::math::Vector3<float>>`
   * and installs process-exit teardown through `atexit`.
   */
  void register_FastVectorVector3fType()
  {
    (void)preregister_FastVectorVector3fType();
  }
} // namespace scfa

scfa::RFastVectorType<moho::math::Vector3f>::~RFastVectorType() = default;

/**
 * Builds `fastvector<Vector3f>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::math::Vector3f>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::math::Vector3f>()->GetName());
  return sName.c_str();
}

/**
 * Returns base lexical text plus reflected vector size for one
 * `fastvector<moho::math::Vector3f>` instance.
 */
fa::string scfa::RFastVectorType<moho::math::Vector3f>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::math::Vector3f>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::math::Vector3f>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::math::Vector3f>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorVector3f;
  serSaveFunc_ = &SaveFastVectorVector3f;
}

scfa::RRef scfa::RFastVectorType<moho::math::Vector3f>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  SCFA_ASSERT(ind >= 0);
  SCFA_ASSERT(obj != nullptr);
  if (!obj) {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<moho::math::Vector3f>();
    out.mObj = nullptr;
    return out;
  }

  auto& elements = *static_cast<scfa::core::FastVectorInline<moho::math::Vector3f>*>(obj);
  SCFA_ASSERT(elements.Data() != nullptr);
  SCFA_ASSERT(static_cast<std::size_t>(ind) < GetCount(obj));

  scfa::RRef out{};
  out.mType = scfa::RTypeOf<moho::math::Vector3f>();
  if (ind < 0 || !elements.Data() || static_cast<std::size_t>(ind) >= GetCount(obj)) {
    out.mObj = nullptr;
    return out;
  }

  out.mObj = elements.Data() + (static_cast<std::size_t>(ind));
  return out;
}

size_t scfa::RFastVectorType<moho::math::Vector3f>::GetCount(
  void* obj
) const
{
  if (!obj) {
    return 0u;
  }

  const auto& elements = *static_cast<const scfa::core::FastVectorInline<moho::math::Vector3f>*>(obj);
  if (!elements.Data()) {
    return 0u;
  }
  return elements.Size();
}

/**
 * Resizes one reflected `fastvector<moho::math::Vector3f>` lane and zero-fills
 * appended elements.
 */
void scfa::RFastVectorType<moho::math::Vector3f>::SetCount(
  void* obj,
  const int count
) const
{
  SCFA_ASSERT(obj != nullptr);
  SCFA_ASSERT(count >= 0);
  if (!obj || count < 0) {
    return;
  }

  const moho::math::Vector3f fill{};
  FastVectorVector3fResize(&fill, static_cast<unsigned int>(count), obj);
}

namespace
{
  struct FastVectorUIntReflectionBootstrap
  {
    FastVectorUIntReflectionBootstrap()
    {
      scfa::register_RFastVectorType_uint();
    }
  };

  [[maybe_unused]] FastVectorUIntReflectionBootstrap gFastVectorUIntReflectionBootstrap;

  struct FastVectorFloatReflectionBootstrap
  {
    FastVectorFloatReflectionBootstrap()
    {
      (void)scfa::register_FastVectorFloatType();
    }
  };

  [[maybe_unused]] FastVectorFloatReflectionBootstrap gFastVectorFloatReflectionBootstrap;

  struct FastVectorStringReflectionBootstrap
  {
    FastVectorStringReflectionBootstrap()
    {
      (void)scfa::register_FastVectorStringType();
    }
  };

  [[maybe_unused]] FastVectorStringReflectionBootstrap gFastVectorStringReflectionBootstrap;

  struct FastVectorVector3fReflectionBootstrap
  {
    FastVectorVector3fReflectionBootstrap()
    {
      (void)scfa::register_FastVectorVector3fType();
    }
  };

  [[maybe_unused]] FastVectorVector3fReflectionBootstrap gFastVectorVector3fReflectionBootstrap;

  struct FastVectorSSTIEntityAttachInfoReflectionBootstrap
  {
    FastVectorSSTIEntityAttachInfoReflectionBootstrap()
    {
      (void)scfa::register_FastVectorSSTIEntityAttachInfoType();
    }
  };

  [[maybe_unused]] FastVectorSSTIEntityAttachInfoReflectionBootstrap gFastVectorSSTIEntityAttachInfoReflectionBootstrap;

  struct FastVectorUnitWeaponInfoReflectionBootstrap
  {
    FastVectorUnitWeaponInfoReflectionBootstrap()
    {
      (void)scfa::register_FastVectorUnitWeaponInfoType();
    }
  };

  [[maybe_unused]] FastVectorUnitWeaponInfoReflectionBootstrap gFastVectorUnitWeaponInfoReflectionBootstrap;

  struct FastVectorSOffsetInfoReflectionBootstrap
  {
    FastVectorSOffsetInfoReflectionBootstrap()
    {
      (void)scfa::register_FastVectorSOffsetInfoType();
    }
  };

  [[maybe_unused]] FastVectorSOffsetInfoReflectionBootstrap gFastVectorSOffsetInfoReflectionBootstrap;

  struct FastVectorSAssignedLocInfoReflectionBootstrap
  {
    FastVectorSAssignedLocInfoReflectionBootstrap()
    {
      (void)scfa::register_FastVectorSAssignedLocInfoType();
    }
  };

  [[maybe_unused]] FastVectorSAssignedLocInfoReflectionBootstrap gFastVectorSAssignedLocInfoReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_FastVectorFloatType_86ef6d,
  scfa::preregister_FastVectorFloatType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorFloatType_86ef6d,
  scfa::register_FastVectorFloatType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorStringType_86ef6d,
  scfa::preregister_FastVectorStringType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorStringType_86ef6d,
  scfa::register_FastVectorStringType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorVector3fType_86ef6d,
  scfa::preregister_FastVectorVector3fType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorVector3fType_86ef6d,
  scfa::register_FastVectorVector3fType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorSSTIEntityAttachInfoType_86ef6d,
  scfa::preregister_FastVectorSSTIEntityAttachInfoType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorSSTIEntityAttachInfoType_86ef6d,
  scfa::register_FastVectorSSTIEntityAttachInfoType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorUnitWeaponInfoType_86ef6d,
  scfa::preregister_FastVectorUnitWeaponInfoType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorUnitWeaponInfoType_86ef6d,
  scfa::register_FastVectorUnitWeaponInfoType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorSOffsetInfoType_86ef6d,
  scfa::preregister_FastVectorSOffsetInfoType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorSOffsetInfoType_86ef6d,
  scfa::register_FastVectorSOffsetInfoType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorSAssignedLocInfoType_86ef6d,
  scfa::preregister_FastVectorSAssignedLocInfoType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorSAssignedLocInfoType_86ef6d,
  scfa::register_FastVectorSAssignedLocInfoType
)
