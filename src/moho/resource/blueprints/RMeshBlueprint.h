// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "scfa/core/reflection/Reflection.h"
#include "legacy/containers/Vector.h"
#include "moho/resource/blueprints/RBlueprint.h"
#include "moho/resource/blueprints/RMeshBlueprintLODTypeInfo.h"

namespace scfa
{
  class ReadArchive;
  class RRef;
  class SerConstructResult;
  class SerSaveConstructArgsResult;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class RScmResource;

  /**
   * Reflection type init for a single mesh LOD descriptor (`sizeof = 0xCC`).
   */
  struct RMeshBlueprintLOD
  {
    fa::string mMeshName;
    fa::string mAlbedoName;
    fa::string mNormalsName;
    fa::string mSpecularName;
    fa::string mLookupName;
    fa::string mSecondaryName;
    fa::string mShaderName;
    float mLodCutoff{1000.0f};
    std::uint8_t mScrolling{0};
    std::uint8_t mOcclude{0};
    std::uint8_t mSilhouette{0};

    /**
     * Default-initializes one mesh LOD descriptor with empty string lanes,
     * default cutoff, and disabled bool flags.
     */
    RMeshBlueprintLOD();

    /**
     * Copy-constructs one mesh LOD descriptor including all path string lanes
     * and scalar flags.
     */
    RMeshBlueprintLOD(const RMeshBlueprintLOD& other);

    /**
     * Releases the seven path-name lanes.
     */
    ~RMeshBlueprintLOD();

    /**
     * Copy-assigns every LOD field in-place: 7 `fa::string` lanes via `std::string::assign(src, 0, npos)`, the
     * `mLodCutoff` float, and the three `{mScrolling, mOcclude, mSilhouette}` byte flags.
     */
    RMeshBlueprintLOD& operator=(const RMeshBlueprintLOD& other);

    /**
     * Resolves mesh/material texture names for this LOD from source path and fallback naming rules (`_lod%d.scm`,
     * `_albedo.dds`, `_normalsTS.dds`, `_SpecTeam.dds`, `_lookup.dds`).
     */
    void Init(const fa::string& sourcePath, std::uint32_t lodIndex);
  };

  /**
   * Reflection type init for `RMeshBlueprint` (`sizeof = 0x80`) and fields:
   * `LODs`, `IconFadeInZoom`, `SortOrder`,
   * `UniformScale`, `StraddleWater`.
   */
  struct RMeshBlueprint : public RBlueprint
  {
    /**
     * Reads the owning rules and the blueprint id and hands back the rules' own `RMeshBlueprint` (owned by the rules,
     * so the archive may not delete it). Inlined into `SerConstructHelper<RMeshBlueprint>::Construct`.
     */
    static void MemberConstruct(
      scfa::ReadArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerConstructResult& result
    );

    /**
     * Saves the owning rules (unowned) and the blueprint id for
     * `MemberConstruct` to look the blueprint up by.
     */
    void MemberSaveConstructArgs(
      scfa::WriteArchive& archive,
      int version,
      const scfa::RRef& ownerRef,
      scfa::SerSaveConstructArgsResult& result
    );

    fa::vector<RMeshBlueprintLOD> mLods;
    float mIconFadeInZoom{0.0f};
    float mSortOrder{0.0f};
    float mUniformScale{1.0f};
    std::uint8_t mStraddleWater{0};
    static scfa::RType* sType;

    /**
     * Forwards to `RBlueprint` base ctor; all member defaults are handled by in-class initializers (`mLods` empty,
     * `mIconFadeInZoom/mSortOrder = 0`, `mUniformScale = 1.0`, `mStraddleWater = 0`).
     */
    RMeshBlueprint(RRuleGameRules* owner, const RResId& resId);

    /**
     * Tears down `mLods`' backing storage (`~vector<RMeshBlueprintLOD>`, destroying each live `RMeshBlueprintLOD`
     * element first), then chains into the `RBlueprint` base destructor.
     */
    ~RMeshBlueprint();

    /**
     * Returns cached reflection descriptor for `RMeshBlueprint`.
     */
    [[nodiscard]] scfa::RType* GetClass() const;

    /**
     * Packs `{this, GetClass()}` as a reflection reference handle.
     */
    scfa::RRef GetDerivedObjectRef();

    /**
     * Initializes each LOD entry using blueprint source-path derived rules.
     */
    void OnInitBlueprint();

    /**
     * Returns the first successfully loaded SCM model resource across this blueprint's LOD chain. Walks `mLods` in
     * order.
     */
    [[nodiscard]] std::shared_ptr<RScmResource> GetMesh() const;
  };
} // namespace moho
