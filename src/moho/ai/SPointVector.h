// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/math/Vector3.h"
#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  template <class T>
  class RVectorType;
  class ReadArchive;
  class WriteArchive;
  struct SerHelperBase;
  class RRef;
} // namespace scfa

namespace moho
{
  class SPointVectorTypeInfo;

  struct SPointVector
  {
    static scfa::RType* sType;

    /**
     * Reads both `Vector3<float>` lanes for `SPointVector` from the archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Writes both `Vector3<float>` lanes for `SPointVector` into the archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    moho::math::Vector3<float> point;
    moho::math::Vector3<float> vector;
  };

  /**
   * Owns reflected metadata for `SPointVector`.
   */
  class SPointVectorTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Preregisters the `SPointVector` RTTI descriptor during startup.
     */
    SPointVectorTypeInfo();

    /**
     * Releases the `SPointVector` reflection descriptor lanes.
     */
    ~SPointVectorTypeInfo() override;

    /**
     * Returns the reflected type label for `SPointVector`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Sets reflected width and finalizes the `SPointVector` type metadata.
     */
    void Init() override;
  };

  /**
   * Constructs the startup-owned `SPointVectorTypeInfo` descriptor and installs
   * process-exit cleanup.
   */
  void register_SPointVectorTypeInfo();

  /**
   * Constructs/preregisters RTTI for `fa::vector<moho::SPointVector>`.
   */
  [[nodiscard]] scfa::RType* register_SPointVectorVectorType();

  /**
   * Registers `vector<SPointVector>` reflection.
   */
  void register_SPointVectorVectorTypeStartup();
} // namespace moho

namespace scfa
{
  /**
   * Reflection/indexing adapter for `fa::vector<moho::SPointVector>`.
   */
  template <>
  class RVectorType<moho::SPointVector> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    /**
     * Frees the `RType` base's two `fa::vector<RField>` storage lanes (`bases_` and `fields_`), and conditionally
     * deletes `this`.
     */
    ~RVectorType() override = default;

    /**
     * Lazily builds and caches the reflected type label
     * `vector<SPointVector>`.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Returns the base lexical text plus `size=<count>` for one reflected
     * `vector<SPointVector>` payload.
     */
    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    /**
     * Exposes the `RIndexed` subobject for `vector<SPointVector>`.
     */
    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    /**
     * Initializes `vector<SPointVector>` reflection metadata and serializer
     * callback lanes.
     */
    void Init() override;

    /**
     * Loads one `vector<SPointVector>` payload from archive and replaces the
     * destination storage.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Saves one `vector<SPointVector>` payload to archive element-by-element.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Returns one reflected element reference at index `ind`.
     */
    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    /**
     * Returns element count for one reflected `vector<SPointVector>` payload.
     */
    size_t GetCount(void* obj) const override;

    /**
     * Resizes one reflected `vector<SPointVector>` payload using zero
     * `SPointVector` fill for growth lanes.
     */
    void SetCount(void* obj, int count) const override;
  };
} // namespace scfa
