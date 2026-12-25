// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "moho/core/TypePool.h"
#include <cstddef>
#include <cstdint>

#include "moho/lua/CScrLuaBinderFwd.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/render/CDecalTypes.h"
#include "moho/script/CScriptObject.h"

namespace moho
{
  class CDecalHandle : public CScriptObject, public InstanceCounter<CDecalHandle>
  {
  public:
    SCFA_TYPE_POOLED(
      CDecalHandle
    ) // Added in our engine implementation (sim_TypePools): its own dense pool

    static scfa::RType* sType;
    static scfa::RType* sPointerType;

    /**
     * Returns cached reflection descriptor for `CDecalHandle`.
     */
    [[nodiscard]]
    static scfa::RType* StaticGetClass();

    /**
     * Lazily resolves and caches reflected RTTI for `CDecalHandle*`.
     */
    [[nodiscard]] static scfa::RType* GetPointerType();

    /**
     * Initializes CScriptObject base state, resets intrusive-list links, and
     * zeroes runtime decal-visibility bookkeeping.
     */
    CDecalHandle();

    /**
     * Binds one script-visible decal-handle object, copies decal payload, and
     * seeds per-handle visibility/runtime tick lanes.
     */
    CDecalHandle(LuaPlus::LuaState* state, std::uint32_t objectId, const SDecalInfo& info, std::uint32_t createdAtTick);

    /**
     * Deserializes base script-object lanes, decal payload, army visibility,
     * and creation tick from the archive.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Serializes base script-object lanes, decal payload, army visibility, and
     * creation tick into the archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    [[nodiscard]]
    scfa::RType* GetClass() const override;

    scfa::RRef GetDerivedObjectRef() override;

    ~CDecalHandle() override;

    [[nodiscard]]
    static CDecalHandle* FromListNode(CDecalHandleListNode* node) noexcept;

    [[nodiscard]]
    static const CDecalHandle* FromListNode(const CDecalHandleListNode* node) noexcept;
#if SCFA_ARCH_64BIT
    [[nodiscard]] static CDecalHandle* FromActiveNode(CDecalActiveNode* node) noexcept;
#endif

  public:
    CDecalHandleListNode mListNode;
    SDecalInfo mInfo;
    /// Added in our engine implementation (sim_DecalSettledSkip): linked into `CDecalBuffer::mActiveHead` while
    /// the decal's visibility can still change; next to the flags the walk reads, so a visit reads one cache line.
#if SCFA_ARCH_64BIT
    CDecalActiveNode mActiveNode;
#endif
    std::uint32_t mArmyVisibilityFlags;
    std::uint8_t mVisibleInFocus;
    std::uint32_t mCreatedAtTick;
  };

  template <>
  class CScrLuaMetatableFactory<CDecalHandle> final : public CScrLuaObjectFactory
  {
  public:
    static CScrLuaMetatableFactory& Instance();

  protected:
    LuaPlus::LuaObject Create(LuaPlus::LuaState* state) override;

  private:
    CScrLuaMetatableFactory();
    static CScrLuaMetatableFactory sInstance;
  };

  /**
   * Returns cached `CDecalHandle` metatable object from Lua object-factory
   * storage.
   */
  LuaPlus::LuaObject* func_CreateCDecalHandleObject(LuaPlus::LuaObject* object, LuaPlus::LuaState* state);

  using CDecalHandleDestroy_LuaFuncDef = ::moho::CScrLuaBinder;
} // namespace moho
