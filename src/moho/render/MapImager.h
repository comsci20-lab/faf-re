// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"

struct lua_State;
namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class CScrLuaInitForm;
  class MeshInstance;
  class MeshRenderer;

  /**
   * Owns a vector of MeshInstance pointers used for rendering map border
   * decoration meshes. ClearBorder releases and truncates that vector.
   */
  class MapImager
  {
  public:
    /**
     * Clears border mesh instances and releases retained vector storage lanes.
     */
    ~MapImager();

    /**
     * Virtual destructor dispatch slot (slot 0).
     */
    virtual void VirtualDtor();

    /**
     * Obtains the MeshRenderer singleton, deletes every MeshInstance in the border mesh list via virtual Release(1),
     * then truncates the vector (sets _Mylast back to _Myfirst, effectively clearing it).
     */
    void ClearBorder();

    /**
     * Resolves the active terrain blueprint, builds one border mesh instance from the requested mesh blueprint name,
     * and appends it to the border instance vector when creation succeeds.
     */
    void AddBorder(const fa::string& meshBlueprintPath);

    /**
     * Each frame, re-centers every border mesh over the active terrain: queries the full terrain-field tier box,
     * averages the X/Z min-max to build a ground-plane center.
     */
    void UpdateMeshStances();

  public:
    fa::vector<MeshInstance*> mMeshInstances;
  };

  /**
   * Toggles global skeleton-debug rendering and mirrors that bool lane into
   * the active simulation-driver sync-filter option flag when present.
   */
  void REN_ShowSkeletons();

  /**
   * Console callback that expects exactly two tokens and adds the requested
   * border mesh blueprint to the active viewport's MapImager.
   */
  void REN_MapBorderAdd(const fa::vector<fa::string>& args);

  /**
   * Console callback that clears the active viewport's MapImager border
   * decoration meshes when a viewport is present.
   */
  void REN_MapBorderClear(const fa::vector<fa::string>& args);

  /**
   * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards
   * to `cfunc_MapBorderAddL`.
   */
  int cfunc_MapBorderAdd(lua_State* luaContext);

  /**
   * Publishes global `MapBorderAdd(blueprintid)` Lua binder metadata into the
   * user init set.
   */
  CScrLuaInitForm* func_MapBorderAdd_LuaFuncDef();

  /**
   * Validates one string argument and asks the active viewport map-imager to
   * add the requested border mesh blueprint.
   */
  int cfunc_MapBorderAddL(LuaPlus::LuaState* state);

  /**
   * Lua C function bound as global "MapBorderClear()". Takes zero arguments.
   * If the global render viewport exists, clears its MapImager border meshes.
   */
  int cfunc_MapBorderClear(struct lua_State* rawState);

  /**
   * Publishes global Lua binder metadata for `MapBorderClear()` into the user
   * init set.
   */
  CScrLuaInitForm* func_MapBorderClear_LuaFuncDef();
} // namespace moho
