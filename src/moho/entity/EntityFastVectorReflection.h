// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/misc/WeakPtr.h"

namespace moho
{
  class Entity;

  struct WeakPtr_Entity
  {
    /**
     * Deserializes one `WeakPtr<Entity>` payload from tracked pointer lanes.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one `WeakPtr<Entity>` payload as an unowned tracked pointer.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);
  };

  template <class T>
  class RWeakPtrType;

  template <>
  class RWeakPtrType<Entity> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    [[nodiscard]] const scfa::RIndexed* IsPointer() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;
  };
} // namespace moho

namespace scfa
{
  template <class T>
  class RFastVectorType;

  template <class T>
  class RVectorType;

  template <>
  class RVectorType<moho::Entity*> final : public scfa::RType, public scfa::RIndexed
  {
  public:
    ~RVectorType() override;

    [[nodiscard]] const char* GetName() const override;

    [[nodiscard]] fa::string GetLexical(const scfa::RRef& ref) const override;

    [[nodiscard]] const scfa::RIndexed* IsIndexed() const override;

    void Init() override;

    scfa::RRef SubscriptIndex(void* obj, int ind) const override;

    size_t GetCount(void* obj) const override;

    void SetCount(void* obj, int count) const override;
  };

  /**
   * Reflection/indexing adapter for `scfa::fastvector<moho::Entity*>`.
   */
  template <>
  class RFastVectorType<moho::Entity*> final : public scfa::RType, public scfa::RIndexed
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
} // namespace scfa

namespace moho
{
  /**
   * Constructs and preregisters RTTI for `WeakPtr<Entity>`.
   */
  [[nodiscard]] scfa::RType* register_WeakPtr_Entity_Type_00();

  /**
   * Registers `WeakPtr<Entity>` reflection.
   */
  void register_WeakPtr_Entity_Type();

  /**
   * Constructs and preregisters RTTI for `vector<Entity*>`.
   */
  [[nodiscard]] scfa::RType* register_VectorEntityPtr_Type_00();

  /**
   * Registers `vector<Entity*>` reflection.
   */
  void register_VectorEntityPtr_Type();

  /**
   * Constructs and preregisters RTTI for `fastvector<Entity*>`.
   */
  [[nodiscard]] scfa::RType* register_FastVectorEntityPtrType_00();

  /**
   * Registers `fastvector<Entity*>` reflection.
   */
  void register_FastVectorEntityPtrType();
} // namespace moho
