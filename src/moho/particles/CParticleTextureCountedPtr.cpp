// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/particles/CParticleTextureCountedPtr.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Global.h"
#include "moho/resource/CParticleTexture.h"
#include "moho/resource/CParticleTextureReflection.h"
#include "moho/resource/ResourceReflectionHelpers.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  template <class T>
  class RFastVectorType;

  template <>
  class RFastVectorType<moho::CountedPtr_CParticleTexture> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RFastVectorType() override;
    [[nodiscard]] const char* GetName() const override;
    /**
     * Returns base lexical text plus reflected vector size for one
     * `fastvector<CountedPtr<CParticleTexture>>` instance.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;
    /**
     * Returns this indexed-interface lane for
     * `fastvector<CountedPtr<CParticleTexture>>` reflection.
     */
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;
    /**
     * Configures reflected element size/version and binds counted-pointer
     * fastvector serializer callbacks.
     */
    void Init() override;
    /**
     * Builds one reflected element reference for
     * `fastvector<CountedPtr<CParticleTexture>>[ind]`.
     */
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;
    /**
     * Returns runtime element count for one reflected
     * `fastvector<CountedPtr<CParticleTexture>>`.
     */
    size_t GetCount(void* obj) const override;
    /**
     * Resizes one reflected `fastvector<CountedPtr<CParticleTexture>>` and
     * default-fills new lanes.
     */
    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa

namespace
{
  using CountedPtrType = moho::RCountedPtrType<moho::CParticleTexture>;
  using CountedPtrFastVectorType = scfa::RFastVectorType<moho::CountedPtr_CParticleTexture>;

  [[nodiscard]] CountedPtrType* AcquireCountedPtrCParticleTextureType()
  {
    static CountedPtrType sInstance;
    return &sInstance;
  }

  [[nodiscard]] CountedPtrFastVectorType* AcquireCountedPtrFastVectorType()
  {
    static CountedPtrFastVectorType sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RType* CachedCParticleTextureType()
  {
    return moho::resource_reflection::ResolveCParticleTextureType();
  }

  [[nodiscard]] scfa::RRef MakeCParticleTextureRef(
    moho::CParticleTexture* const value
  )
  {
    scfa::RRef out{};
    scfa::RRef_CParticleTexture(&out, value);
    if (out.mType == nullptr) {
      out.mType = CachedCParticleTextureType();
    }
    return out;
  }

  void LoadCountedPtrCParticleTexture(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const counted = static_cast<moho::CountedPtr_CParticleTexture*>(objectPtr);
    if (!counted || !archive) {
      return;
    }

    moho::CParticleTexture* texture = nullptr;
    archive->ReadPointer_CParticleTexture(&texture, ownerRef);
    (void)moho::AssignCountedParticleTexturePtr(counted, texture);
  }

  void SaveCountedPtrCParticleTexture(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    auto* const counted = static_cast<moho::CountedPtr_CParticleTexture*>(objectPtr);
    if (!counted || !archive) {
      return;
    }

    const scfa::RRef objectRef = MakeCParticleTextureRef(moho::GetCountedParticleTextureRawPointer(*counted));
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    scfa::WriteRawPointer(archive, objectRef, scfa::TrackedPointerState::Shared, owner);
  }

  /**
   * Loads one reflected `fastvector<CountedPtr<CParticleTexture>>` payload
   * from archive count + lanes.
   */
  void LoadFastVectorCountedPtrCParticleTexture(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>*>(objectPtr);

    unsigned int count = 0;
    archive->ReadCount(&count);

    // `fastvector<CountedPtr<CParticleTexture>>::resize`: released on shrink,
    // retained on grow, through CountedPtr's own destructor and copy
    // constructor.
    const moho::CountedPtr_CParticleTexture fill{};
    vec.resize(static_cast<std::size_t>(count), fill);

    scfa::RType* const elementType = scfa::RTypeOf<moho::CountedPtr_CParticleTexture>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Read(elementType, &vec[i], owner);
    }
  }

  /**
   * Saves one reflected `fastvector<CountedPtr<CParticleTexture>>` payload as
   * archive count + lanes.
   */
  void SaveFastVectorCountedPtrCParticleTexture(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    if (!archive || objectPtr == 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>*>(objectPtr);
    const unsigned int count = static_cast<unsigned int>(vec.size());
    archive->WriteUInt(count);

    scfa::RType* const elementType = scfa::RTypeOf<moho::CountedPtr_CParticleTexture>();
    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(elementType, &vec[i], owner);
    }
  }

} // namespace

namespace moho
{
  /**
   * Returns the raw particle-texture pointer lane from one counted-pointer
   * wrapper.
   */
  CParticleTexture* GetCountedParticleTextureRawPointer(
    const CountedPtr_CParticleTexture& countedTexture
  ) noexcept
  {
    return countedTexture.tex;
  }

  /**
   * Releases one counted particle-texture pointer lane and clears it.
   */
  void ResetCountedParticleTexturePtr(
    CountedPtr_CParticleTexture& countedTexture
  ) noexcept
  {
    if (countedTexture.tex != nullptr) {
      (void)countedTexture.tex->ReleaseReferenceAtomic();
    }
    countedTexture.tex = nullptr;
  }

  /**
   * Rebinds one counted particle-texture pointer lane while preserving
   * intrusive reference-count semantics.
   */
  CountedPtr_CParticleTexture* AssignCountedParticleTexturePtr(
    CountedPtr_CParticleTexture* const target,
    CParticleTexture* const texture
  ) noexcept
  {
    if (target == nullptr) {
      return nullptr;
    }

    if (target->tex != texture) {
      if (target->tex != nullptr) {
        (void)target->tex->ReleaseReferenceAtomic();
      }

      target->tex = texture;

      if (texture != nullptr) {
        texture->AddReferenceAtomic();
      }
    }

    return target;
  }

  RCountedPtrType<moho::CParticleTexture>::RCountedPtrType()
    : scfa::RType()
    , scfa::RIndexed()
  {
    scfa::PreRegisterRType(typeid(moho::CountedPtr<moho::CParticleTexture>), this);
  }

  /**
   * Releases dynamic reflection field/base lanes and resets object vtable to
   * `scfa::RObject` during teardown.
   */
  RCountedPtrType<moho::CParticleTexture>::~RCountedPtrType() = default;

  /**
   * Builds `CountedPtr<CParticleTexture>` once from the resolved
   * particle-texture type name and returns it.
   */
  const char* RCountedPtrType<moho::CParticleTexture>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("CountedPtr<%s>", CachedCParticleTextureType()->GetName());
    return sName.c_str();
  }

  /**
   * Returns `"NULL"` for empty counted pointers; otherwise returns bracketed
   * pointee lexical text for the texture object.
   */
  fa::string RCountedPtrType<moho::CParticleTexture>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    auto* const counted = static_cast<const moho::CountedPtr_CParticleTexture*>(ref.mObj);
    if (!counted || !counted->tex) {
      return fa::string("NULL");
    }

    const scfa::RRef textureRef = MakeCParticleTextureRef(counted->tex);
    const fa::string inner = textureRef.GetLexical();
    return scfa::STR_Printf("[%s]", inner.c_str());
  }

  /**
   * Returns this indexed-interface lane for counted-pointer reflection.
   */
  const scfa::RIndexed* RCountedPtrType<moho::CParticleTexture>::IsIndexed() const
  {
    return static_cast<const scfa::RIndexed*>(this);
  }

  /**
   * Returns this pointer/indexed interface lane for counted-pointer reflection.
   */
  const scfa::RIndexed* RCountedPtrType<moho::CParticleTexture>::IsPointer() const
  {
    return static_cast<const scfa::RIndexed*>(this);
  }

  /**
   * Configures reflected counted-pointer size/version and binds serializer
   * callbacks.
   */
  void RCountedPtrType<moho::CParticleTexture>::Init()
  {
    size_ = sizeof(moho::CountedPtr_CParticleTexture);
    version_ = 1;
    serLoadFunc_ = &SerLoad;
    serSaveFunc_ = &SerSave;
  }

  /**
   * Builds one reflected pointer reference to the counted texture lane.
   */
  scfa::RRef RCountedPtrType<moho::CParticleTexture>::SubscriptIndex(
    void* obj,
    const int
  ) const
  {
    auto* const counted = static_cast<moho::CountedPtr_CParticleTexture*>(obj);
    return MakeCParticleTextureRef(counted ? counted->tex : nullptr);
  }

  /**
   * Returns `1` when counted pointer stores a texture; otherwise returns `0`.
   */
  size_t RCountedPtrType<moho::CParticleTexture>::GetCount(
    void* obj
  ) const
  {
    auto* const counted = static_cast<moho::CountedPtr_CParticleTexture*>(obj);
    return (counted && counted->tex) ? 1u : 0u;
  }

  /**
   * Loads one counted-pointer texture lane through shared-pointer archive path.
   */
  void RCountedPtrType<moho::CParticleTexture>::SerLoad(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    LoadCountedPtrCParticleTexture(archive, objectPtr, 0, ownerRef);
  }

  /**
   * Saves one counted-pointer texture lane through shared-pointer archive path.
   */
  void RCountedPtrType<moho::CParticleTexture>::SerSave(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int,
    scfa::RRef* ownerRef
  )
  {
    SaveCountedPtrCParticleTexture(archive, objectPtr, 0, ownerRef);
  }

  /**
   * Constructs/preregisters RTTI metadata for `CountedPtr<CParticleTexture>`.
   */
  scfa::RType* preregister_CountedPtrCParticleTextureType()
  {
    CountedPtrType* const type = AcquireCountedPtrCParticleTextureType();
    moho::CountedPtr_CParticleTexture::sType = type;
    scfa::PreRegisterRType(typeid(moho::CountedPtr<moho::CParticleTexture>), type);
    return type;
  }

  /**
   * Registers `CountedPtr<CParticleTexture>` reflection.
   */
  void register_CountedPtrCParticleTextureType()
  {
    (void)preregister_CountedPtrCParticleTextureType();
  }

  /**
   * Constructs/preregisters RTTI metadata for `fastvector<CountedPtr<CParticleTexture>>`.
   */
  scfa::RType* preregister_FastVectorCountedPtrCParticleTextureType()
  {
    CountedPtrFastVectorType* const type = AcquireCountedPtrFastVectorType();
    scfa::PreRegisterRType(typeid(scfa::fastvector<moho::CountedPtr<moho::CParticleTexture>>), type);
    return type;
  }

  /**
   * Registers `fastvector<CountedPtr<CParticleTexture>>` reflection.
   */
  void register_FastVectorCountedPtrCParticleTextureType()
  {
    (void)preregister_FastVectorCountedPtrCParticleTextureType();
  }
} // namespace moho

namespace scfa
{
  /**
   * Releases reflection field/base lanes for counted-pointer fastvector
   * descriptor teardown.
   */
  RFastVectorType<moho::CountedPtr_CParticleTexture>::~RFastVectorType() = default;

  /**
   * Builds `fastvector<CountedPtr<CParticleTexture>>` once from the resolved
   * counted-particle-texture type name and returns it.
   */
  const char* RFastVectorType<moho::CountedPtr_CParticleTexture>::GetName() const
  {
    static const fa::string sName =
      scfa::STR_Printf("fastvector<%s>", scfa::RTypeOf<moho::CountedPtr_CParticleTexture>()->GetName());
    return sName.c_str();
  }

  /**
   * Returns base lexical text plus reflected vector size for one
   * `fastvector<CountedPtr<CParticleTexture>>` instance.
   */
  fa::string RFastVectorType<moho::CountedPtr_CParticleTexture>::GetLexical(
    const scfa::RRef& ref
  ) const
  {
    const fa::string base = scfa::RType::GetLexical(ref);
    return scfa::STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(GetCount(ref.mObj)));
  }

  /**
   * Returns this indexed-interface lane for
   * `fastvector<CountedPtr<CParticleTexture>>` reflection.
   */
  const scfa::RIndexed* RFastVectorType<moho::CountedPtr_CParticleTexture>::IsIndexed() const
  {
    return this;
  }

  /**
   * Configures reflected element size/version and binds counted-pointer
   * fastvector serializer callbacks.
   */
  void RFastVectorType<moho::CountedPtr_CParticleTexture>::Init()
  {
    size_ = sizeof(scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>);
    version_ = 1;
    serLoadFunc_ = &LoadFastVectorCountedPtrCParticleTexture;
    serSaveFunc_ = &SaveFastVectorCountedPtrCParticleTexture;
  }

  /**
   * Builds one reflected element reference for
   * `fastvector<CountedPtr<CParticleTexture>>[ind]`.
   */
  scfa::RRef RFastVectorType<moho::CountedPtr_CParticleTexture>::SubscriptIndex(
    void* obj,
    const int ind
  ) const
  {
    scfa::RRef out{};
    out.mType = scfa::RTypeOf<moho::CountedPtr_CParticleTexture>();
    out.mObj = nullptr;
    if (!obj || ind < 0) {
      return out;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>*>(obj);
    if (vec.Data() == nullptr || static_cast<std::size_t>(ind) >= GetCount(obj)) {
      return out;
    }

    out.mObj = vec.Data() + ind;
    return out;
  }

  /**
   * Returns runtime element count for one reflected
   * `fastvector<CountedPtr<CParticleTexture>>`.
   */
  size_t RFastVectorType<moho::CountedPtr_CParticleTexture>::GetCount(
    void* obj
  ) const
  {
    if (!obj) {
      return 0u;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>*>(obj);
    if (vec.Data() == nullptr) {
      return 0u;
    }

    return vec.size();
  }

  /**
   * Resizes one reflected `fastvector<CountedPtr<CParticleTexture>>` and
   * default-fills new lanes.
   */
  void RFastVectorType<moho::CountedPtr_CParticleTexture>::SetCount(
    void* obj,
    const int count
  ) const
  {
    if (!obj || count < 0) {
      return;
    }

    auto& vec = *static_cast<scfa::core::FastVectorInline<moho::CountedPtr_CParticleTexture>*>(obj);
    // `fastvector<CountedPtr<CParticleTexture>>::resize`.
    const moho::CountedPtr_CParticleTexture fill{};
    vec.resize(static_cast<std::size_t>(count), fill);
  }
} // namespace scfa

namespace
{
  struct CParticleTextureCountedPtrReflectionBootstrap
  {
    CParticleTextureCountedPtrReflectionBootstrap()
    {
      (void)moho::register_CountedPtrCParticleTextureType();
      (void)moho::register_FastVectorCountedPtrCParticleTextureType();
    }
  };

  [[maybe_unused]] CParticleTextureCountedPtrReflectionBootstrap gCParticleTextureCountedPtrReflectionBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CountedPtrCParticleTextureType_d01659,
  moho::preregister_CountedPtrCParticleTextureType
)
SCFA_PREREGISTER_INIT(
  register_CountedPtrCParticleTextureType_d01659,
  moho::register_CountedPtrCParticleTextureType
)
SCFA_PREREGISTER_INIT(
  preregister_FastVectorCountedPtrCParticleTextureType_d01659,
  moho::preregister_FastVectorCountedPtrCParticleTextureType
)
SCFA_PREREGISTER_INIT(
  register_FastVectorCountedPtrCParticleTextureType_d01659,
  moho::register_FastVectorCountedPtrCParticleTextureType
)
