// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/audio/SAudioRequest.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  /**
   * Constructs and preregisters `fastvector<SAudioRequest>` RTTI.
   */
  void register_FastVectorSAudioRequestType();
} // namespace moho

namespace scfa
{
  template <class T>
  class RFastVectorType;

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::SAudioRequest>` — a
   * value-element FastVector reflection modeled on the reviewed sibling
   * `RFastVectorType<moho::SAniManipBinding>`. `SAudioRequest` is a 28-byte
   * (0x1C) audio request record; the element (de)serialize lanes read/write
   * request values through `moho::SAudioRequest::sType`.
   */
  template <>
  class RFastVectorType<moho::SAudioRequest> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    /**
     * Constructs/preregisters startup RTTI metadata for
     * `scfa::fastvector<moho::SAudioRequest>`.
     */
    RFastVectorType();

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace
{
  using FastVectorSAudioRequestType = scfa::RFastVectorType<moho::SAudioRequest>;

  [[nodiscard]] FastVectorSAudioRequestType* AcquireFastVectorSAudioRequestType()
  {
    static FastVectorSAudioRequestType sInstance;
    return &sInstance;
  }

  /**
   * Reads the element count, resizes the destination `fastvector<SAudioRequest>` runtime view, and deserializes each
   * element in place (forwarding the caller's owner reference). Bound as `serLoadFunc_`.
   */
  void LoadFastVectorSAudioRequest(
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

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAudioRequest>*>(objectPtr);
    moho::SAudioRequest fill{};
    vec.resize(static_cast<std::size_t>(count), fill);

    scfa::RType* const elementType = scfa::RTypeOf<moho::SAudioRequest>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(elementType, &vec[i], owner);
    }
  }

  /**
   * Writes the element count then serializes each `SAudioRequest` in place
   * (forwarding the caller's owner reference). Bound as `serSaveFunc_`.
   */
  void SaveFastVectorSAudioRequest(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAudioRequest>*>(objectPtr);
    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);

    scfa::RType* const elementType = scfa::RTypeOf<moho::SAudioRequest>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(elementType, &vec[i], owner);
    }
  }

  struct SAudioRequestFastVectorReflectionBootstrap
  {
    SAudioRequestFastVectorReflectionBootstrap()
    {
      moho::register_FastVectorSAudioRequestType();
    }
  };

  [[maybe_unused]] SAudioRequestFastVectorReflectionBootstrap gSAudioRequestFastVectorReflectionBootstrap;
} // namespace

namespace scfa
{
  /**
   * Preregisters this descriptor under `typeid(scfa::fastvector<moho::SAudioRequest>)`.
   */
  RFastVectorType<moho::SAudioRequest>::RFastVectorType()
  {
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::SAudioRequest>), this);
  }

  /**
   * Builds `fastvector<SAudioRequest>` once from the element type name and
   * returns it.
   */
  const char* RFastVectorType<moho::SAudioRequest>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::SAudioRequest>()->GetName());
    return sName.c_str();
  }

  /**
   * Renders `"<base RType lexical>, size=<count>"`.
   */
  fa::string RFastVectorType<moho::SAudioRequest>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  /**
   * Returns the `RIndexed` subobject, or null for a null `this`.
   */
  const scfa::RIndexed* RFastVectorType<moho::SAudioRequest>::IsIndexed() const
  {
    return this;
  }

  /**
   * Records the container byte-size (0x10 = `sizeof(fastvector runtime view)`),
   * version 1, and installs the element (de)serialize callbacks.
   */
  void RFastVectorType<moho::SAudioRequest>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::SAudioRequest>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorSAudioRequest;
    serSaveFunc_ = &SaveFastVectorSAudioRequest;
  }

  /**
   * Wraps `&vec[ind]` (a `moho::SAudioRequest*` slot inside the FastVector
   * storage) as one `scfa::RRef_SAudioRequest` reference.
   */
  scfa::RRef RFastVectorType<moho::SAudioRequest>::SubscriptIndex(
    void* const obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    out = scfa::MakeRRef<moho::SAudioRequest>(nullptr);
    if (!obj || ind < 0) {
      return out;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAudioRequest>*>(obj);
    if (vec.Data() == nullptr || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return out;
    }

    out = scfa::MakeRRef<moho::SAudioRequest>(vec.Data() + ind);
    return out;
  }

  /**
   * Returns the element count (`(end - begin) / 28`), or 0 when unallocated.
   */
  size_t RFastVectorType<moho::SAudioRequest>::GetCount(
    void* const obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAudioRequest>*>(obj);
    if (vec.Data() == nullptr) {
      return 0u;
    }

    return vec.size();
  }

  /**
   * Resizes the underlying `fastvector<SAudioRequest>` storage to `count`,
   * zero-filling any growth.
   */
  void RFastVectorType<moho::SAudioRequest>::SetCount(
    void* const obj,
    const int count
  ) const
  {
    if (!obj || count < 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::SAudioRequest>*>(obj);
    moho::SAudioRequest fill{};
    vec.resize(static_cast<std::size_t>(count), fill);
  }
} // namespace scfa

namespace moho
{
  void register_FastVectorSAudioRequestType()
  {
    (void)AcquireFastVectorSAudioRequestType();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_FastVectorSAudioRequestType_9ff453,
  moho::register_FastVectorSAudioRequestType
)
