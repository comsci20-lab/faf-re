// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/containers/FastVectorSOCellPosReflection.h"

#include <cstddef>
#include <typeinfo>

#include "scfa/core/containers/FastVectorUIntReflection.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"

namespace
{
  /**
   * Reads/populates `moho::SOCellPos::sType` directly. Mirrors the already-established idiom in
   * `CUnitMeleeAttackTargetTask.cpp`'s own file-local `CachedSOCellPosType()`.
   */
  [[nodiscard]] scfa::RType* CachedSOCellPosType()
  {
    scfa::RType* type = moho::SOCellPos::sType;
    if (!type) {
      type = scfa::LookupRType(typeid(moho::SOCellPos));
      moho::SOCellPos::sType = type;
    }
    return type;
  }

  /**
   * Reads count for one reflected `fastvector<moho::SOCellPos>`, resizes with invalid-cell sentinel fill
   * (`x = z = -32768`), then deserializes each lane through `ReadArchive::Read`.
   */
  void LoadFastVectorSOCellPos(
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

    constexpr moho::SOCellPos fill{-32768, -32768};
    scfa::FastVectorSOCellPosResize(&fill, count, storage);

    scfa::RType* const soCellPosType = CachedSOCellPosType();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    auto& cells = *static_cast<scfa::core::FastVectorInline<moho::SOCellPos>*>(storage);
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(soCellPosType, cells.Data() + i, owner);
    }
  }

  /**
   * Writes one reflected `fastvector<moho::SOCellPos>` payload as archive count
   * plus per-lane reflected `SOCellPos` serialization.
   */
  void SaveFastVectorSOCellPos(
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

    const auto& cells = *static_cast<const scfa::core::FastVectorInline<moho::SOCellPos>*>(storage);
    const unsigned int count = cells.Data() ? static_cast<unsigned int>(cells.Size()) : 0u;
    archive->WriteUInt(count);

    scfa::RType* const soCellPosType = CachedSOCellPosType();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(soCellPosType, cells.Data() + i, owner);
    }
  }

  [[nodiscard]] scfa::RFastVectorType<moho::SOCellPos>* AcquireFastVectorSOCellPosType()
  {
    static scfa::RFastVectorType<moho::SOCellPos> sInstance;
    return &sInstance;
  }

  struct FastVectorSOCellPosReflectionBootstrap
  {
    FastVectorSOCellPosReflectionBootstrap()
    {
      scfa::register_RFastVectorType_SOCellPos();
    }
  };

  [[maybe_unused]] FastVectorSOCellPosReflectionBootstrap gFastVectorSOCellPosReflectionBootstrap;
} // namespace

/**
 * Constructs the `fastvector<moho::SOCellPos>` reflection descriptor.
 */
void scfa::register_RFastVectorType_SOCellPos()
{
  (void)AcquireFastVectorSOCellPosType();
}

scfa::RFastVectorType<moho::SOCellPos>::RFastVectorType()
  : scfa::RType()
  , scfa::RIndexed()
{
  scfa::PreRegisterRType(typeid(scfa::fastvector<moho::SOCellPos>), this);
}

scfa::RFastVectorType<moho::SOCellPos>::~RFastVectorType() = default;

/**
 * Builds `fastvector<SOCellPos>` once and returns it.
 */
const char* scfa::RFastVectorType<moho::SOCellPos>::GetName() const
{
  static const fa::string sName = scfa::STR_Printf("fastvector<%s>", CachedSOCellPosType()->GetName());
  return sName.c_str();
}

fa::string scfa::RFastVectorType<moho::SOCellPos>::GetLexical(
  const scfa::RRef& ref
) const
{
  const fa::string base = scfa::RType::GetLexical(ref);
  return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
}

const scfa::RIndexed* scfa::RFastVectorType<moho::SOCellPos>::IsIndexed() const
{
  return this;
}

void scfa::RFastVectorType<moho::SOCellPos>::Init()
{
  size_ = sizeof(scfa::core::FastVectorInline<moho::SOCellPos>);
  version_ = 1;
  serLoadFunc_ = &LoadFastVectorSOCellPos;
  serSaveFunc_ = &SaveFastVectorSOCellPos;
}

/**
 * Builds one reflected element reference for
 * `fastvector<moho::SOCellPos>[ind]`.
 */
scfa::RRef scfa::RFastVectorType<moho::SOCellPos>::SubscriptIndex(
  void* obj,
  const int ind
) const
{
  auto& cells = *static_cast<scfa::core::FastVectorInline<moho::SOCellPos>*>(obj);
  scfa::RRef out{};
  out = scfa::MakeRRef<moho::SOCellPos>(cells.Data() + static_cast<std::size_t>(ind));
  return out;
}

size_t scfa::RFastVectorType<moho::SOCellPos>::GetCount(
  void* obj
) const
{
  const auto& cells = *static_cast<const scfa::core::FastVectorInline<moho::SOCellPos>*>(obj);
  return cells.Size();
}

void scfa::RFastVectorType<moho::SOCellPos>::SetCount(
  void* obj,
  const int count
) const
{
  constexpr moho::SOCellPos fill{-32768, -32768};
  scfa::FastVectorSOCellPosResize(&fill, static_cast<unsigned int>(count), obj);
}
