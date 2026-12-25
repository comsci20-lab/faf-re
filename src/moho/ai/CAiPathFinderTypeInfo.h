// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  class CAiPathFinderTypeInfo : public scfa::RType
  {
  public:
    ~CAiPathFinderTypeInfo() override;

    [[nodiscard]]
    const char* GetName() const override;

    void Init() override;

    /**
     * Registers `IPathTraveler` as a reflected base at offset 0.
     */
    static void AddBase_IPathTraveler(scfa::RType* typeInfo);

    /**
     * Registers the NavPath broadcaster as a reflected base.
     */
    static void Addbase_Broadcaster_NavPath(scfa::RType* typeInfo);

    /**
     * Allocates and constructs one `CAiPathFinder` object for reflection use,
     * then returns its typed reflection reference.
     */
    static scfa::RRef NewRef();

    /**
     * Deletes one heap-owned `CAiPathFinder` object.
     */
    static void Delete(void* objectStorage);

    /**
     * Placement-constructs one `CAiPathFinder` object in caller-provided
     * storage, then returns its typed reflection reference.
     */
    static scfa::RRef CtrRef(void* objectStorage);

    /**
     * Runs in-place destructor for one `CAiPathFinder` object without freeing
     * storage.
     */
    static void Destruct(void* objectStorage);
  };

  /**
   * Constructs/preregisters startup RTTI descriptor for `CAiPathFinder`.
   */
  void register_CAiPathFinderTypeInfo();

  /**
   * Constructs/preregisters reflected `std::list<scfa::Rect2<int>>` type-info.
   */
  void register_Rect2iListTypeInfo();

} // namespace moho
