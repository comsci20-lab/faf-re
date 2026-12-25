// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/EntityCategorySetTypeInfo.h"

#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "moho/resource/blueprints/RBlueprint.h"

namespace
{
  // No standalone instance of this base is registered. Registering one for
  // typeid(EntityCategorySet) shadowed EntityCategoryTypeInfo - the only type
  // that installs the reference-lifecycle callbacks - so every category set
  // handed to Lua came back "not copy constructible".

  [[nodiscard]] scfa::RType* CachedRBlueprintPointerType()
  {
    if (!moho::RBlueprint::sPointerType) {
      try {
        moho::RBlueprint::sPointerType = scfa::LookupRType(typeid(moho::RBlueprint*));
      } catch (...) {
        // RPointerType<RBlueprint> preregistration is still being
        // reconstructed; preserve runtime continuity for naming.
        return nullptr;
      }
    }
    return moho::RBlueprint::sPointerType;
  }
} // namespace

namespace moho
{
  BVSetRType<const RBlueprint*, EntityCategoryHelper>::~BVSetRType() = default;

  const char* BVSetRType<const RBlueprint*, EntityCategoryHelper>::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf(
      "BVSet<%s,%s>", CachedRBlueprintPointerType()->GetName(), EntityCategoryHelper::StaticGetClass()->GetName()
    );
    return sName.c_str();
  }

  void BVSetRType<const RBlueprint*, EntityCategoryHelper>::Init()
  {
    size_ = sizeof(EntityCategorySet);
    version_ = 1;
    serLoadFunc_ = &EntityCategory::SerLoad;
    serSaveFunc_ = &EntityCategory::SerSave;
  }
} // namespace moho
