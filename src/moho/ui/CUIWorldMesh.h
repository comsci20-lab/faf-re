// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "moho/script/CScriptObject.h"
#include "moho/math/AxisAlignedBox3.h"
#include "moho/math/Sphere3.h"

namespace moho
{
  class MeshInstance;

  class CUIWorldMesh : public CScriptObject
  {
  public:
    static scfa::RType* sType;

    /**
     * Returns cached reflection descriptor for `CUIWorldMesh`.
     */
    [[nodiscard]] scfa::RType* GetClass() const override;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef() override;

    /**
     * Initializes one script-visible world-mesh owner and binds the provided
     * Lua object.
     */
    explicit CUIWorldMesh(const LuaPlus::LuaObject& luaObject);

    /**
     * Releases the owned mesh-instance lane when the mesh renderer runtime is
     * still available, then tears down base script-object storage.
     */
    ~CUIWorldMesh() override;

    /**
     * Added in our engine implementation: deletes every world mesh whose Lua object lives in `state` (its root), as
     * Lua's `Destroy` does for one.
     */
    static int DestroyAllOf(LuaPlus::LuaState* state);

    /**
     * Resolves one world-mesh descriptor table and updates the owned mesh
     * instance from either direct model/material lanes or unit blueprint data.
     */
    void SetMesh(const LuaPlus::LuaObject& meshDescriptor);

    /**
     * Refreshes the owned mesh instance's interpolated lanes and copies its current world-space bounding sphere into
     * `outSphere`. Leaves `outSphere` untouched when no mesh instance is bound, and returns it either way.
     */
    moho::math::Sphere3f& GetWorldSphere(moho::math::Sphere3f& outSphere) const;

    /**
     * Refreshes the owned mesh instance's interpolated lanes and copies its current world-space axis-aligned bounds
     * into `outBounds`. Leaves `outBounds` untouched when no mesh instance is bound.
     */
    moho::math::AxisAlignedBox3f& GetWorldBounds(moho::math::AxisAlignedBox3f& outBounds) const;

  public:
    MeshInstance* mMeshInstance = nullptr;
  };
} // namespace moho
