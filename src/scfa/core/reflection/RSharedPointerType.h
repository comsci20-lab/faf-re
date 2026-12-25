// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <typeinfo>

#include <memory>
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  namespace detail
  {
    inline constexpr char kReflectSharedPtrHeaderPath[] = __FILE__;
  }

  /**
   * The 11-slot primary vtable overrides the destructor, `GetName`,
   * `GetLexical`, `IsIndexed`, `IsPointer` and `Init`; the 4-slot `RIndexed`
   * one overrides `SubscriptIndex` and `GetCount` and keeps the base `SetCount`
   * and `AssignPointer`. `Init` sets only the size: a shared pointer is loaded
   * and saved through the archive's pointer table (`ReadPointerShared`,
   * `WritePointer`), never through this type.
   *
   * Constructing one preregisters it for `typeid(boost::shared_ptr<T>)`.
   *
   * `RSharedPointerType<moho::CAniPose>`, the object:
   */
  template <class T>
  struct RSharedPointerType : RType, RIndexed
  {
    using pointer_type = std::shared_ptr<T>;

    RSharedPointerType()
    {
      PreRegisterRType(typeid(pointer_type), this);
    }

    /**
     * `shared_ptr<` + the pointee type's name + `>`, formatted once: the type name saved games carry.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName = STR_Printf("shared_ptr<%s>", RTypeOf<T>()->GetName());
      return sName.c_str();
    }

    /**
     * `NULL` for an empty pointer, otherwise the pointee's lexical text in
     * brackets.
     */
    [[nodiscard]] fa::string GetLexical(
      const RRef& ref
    ) const override
    {
      const pointer_type& pointer = *static_cast<const pointer_type*>(ref.mObj);
      if (!pointer) {
        return fa::string("NULL");
      }
      const fa::string pointee = RTypeOf<T>()->GetLexical(MakeRRef(pointer.get()));
      return STR_Printf("[%s]", pointee.c_str());
    }

    [[nodiscard]] const RIndexed* IsIndexed() const override
    {
      return this;
    }

    [[nodiscard]] const RIndexed* IsPointer() const override
    {
      return this;
    }

    void Init() override
    {
      size_ = sizeof(pointer_type);
    }

    /**
     * The pointee as element 0; any other index trips the assert.
     */
    [[nodiscard]] RRef SubscriptIndex(
      void* const obj,
      const int ind
    ) const override
    {
      if (ind != 0) {
        HandleAssertFailure("invariant broken: index == 0", 65, detail::kReflectSharedPtrHeaderPath);
      }
      return MakeRRef(static_cast<pointer_type*>(obj)->get());
    }

    /**
     * One element while the pointer is set.
     */
    [[nodiscard]] size_t GetCount(
      void* const obj
    ) const override
    {
      return static_cast<pointer_type*>(obj)->get() != nullptr ? 1u : 0u;
    }
  };
} // namespace scfa
