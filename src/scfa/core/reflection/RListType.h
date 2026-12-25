// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"

namespace scfa
{
  /**
   * Constructing one preregisters it for `typeid(fa::list<T>)`; the startup
   * function that builds each instance is this constructor inlined (the vptr
   * store).
   */
  template <class T>
  struct RListType : RType
  {
    using list_type = fa::list<T>;

    RListType()
    {
      PreRegisterRType(typeid(list_type), this);
    }

    /**
     * `list<` + the element type's name + `>`, formatted once.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName = STR_Printf("list<%s>", RTypeOf<T>()->GetName());
      return sName.c_str();
    }

    /**
     * The inherited lexical text followed by the list's size.
     */
    [[nodiscard]] fa::string GetLexical(
      const RRef& ref
    ) const override
    {
      const fa::string base = RType::GetLexical(ref);
      return STR_Printf("%s, size=%d", base.c_str(), static_cast<int>(static_cast<const list_type*>(ref.mObj)->size()));
    }

    /**
     * A 0x0C list header at version 1, loaded and saved by `SerLoad`/`SerSave`.
     */
    void Init() override
    {
      size_ = sizeof(list_type);
      version_ = 1;
      serLoadFunc_ = &SerLoad;
      serSaveFunc_ = &SerSave;
    }

    /**
     * Reads the element count, clears the list, then reads each element into a fresh `T` (`ReadElement`: a value
     * through its reflected type, a raw pointer or a `boost::shared_ptr` as a tracked pointer) and appends it.
     */
    static void SerLoad(
      ReadArchive* const archive,
      void* const objectPtr,
      const int,
      RRef* const ownerRef
    )
    {
      list_type& list = *static_cast<list_type*>(objectPtr);

      unsigned int count = 0;
      archive->ReadCount(&count);
      list.clear();
      for (unsigned int i = 0; i < count; ++i) {
        T value;
        ReadElement(archive, value, ownerRef);
        list.push_back(value);
      }
    }

    /**
     * Writes the element count, then each element (`WriteElement`).
     */
    static void SerSave(
      WriteArchive* const archive,
      void* const objectPtr,
      const int,
      RRef* const ownerRef
    )
    {
      const list_type& list = *static_cast<const list_type*>(objectPtr);

      archive->WriteUInt(static_cast<unsigned int>(list.size()));
      for (const T& value : list) {
        WriteElement(archive, value, ownerRef);
      }
    }
  };
} // namespace scfa
