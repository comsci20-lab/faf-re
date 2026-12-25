// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RMeshBlueprint.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
#include <string>
#include <string_view>
#include <typeinfo>

#include <memory>
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/resource/RResId.h"
#include "moho/resource/RScmResource.h"
#include "moho/resource/ResourceManager.h"
#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/sim/RRuleGameRules.h"

namespace moho
{
  namespace
  {

    [[nodiscard]] std::string ExtractMeshFamilyPrefix(
      const std::string_view sourcePath
    )
    {
      const std::size_t markerPos = sourcePath.rfind('_');
      if (markerPos == std::string_view::npos) {
        return std::string{sourcePath};
      }
      return std::string{sourcePath.substr(0, markerPos)};
    }

    /**
     * Does `resourceName` resolve to a real file? These are VFS paths -
     * `/env/evergreen/props/trees/groups/Pine06_GroupA_lod0.scm` lives inside `env.scd`, not on the host filesystem.
     */
    [[nodiscard]] bool ResourceFileExists(
      const std::string_view resourceName
    )
    {
      if (resourceName.empty()) {
        return false;
      }

      FWaitHandleSet* const waitHandleSet = FILE_GetWaitHandleSet();
      if (waitHandleSet == nullptr || waitHandleSet->mHandle == nullptr) {
        return false;
      }

      fa::string requestedPath{};
      requestedPath.assign_owned(resourceName);

      fa::string resolvedPath{};
      const fa::string* const resolved =
        waitHandleSet->mHandle->FindFile(&resolvedPath, requestedPath.c_str(), nullptr);
      return resolved != nullptr && !resolved->empty();
    }

    void ResolveExplicitOrFallbackPath(
      fa::string& destination,
      const std::string_view sourcePath,
      const std::string_view fallbackName
    )
    {
      if (!destination.empty()) {
        fa::string sourcePathText;
        sourcePathText.assign_owned(sourcePath);
        const fa::string completedPath = RES_CompletePath(destination.c_str(), sourcePathText.c_str());
        destination.assign_owned(completedPath.view());
        return;
      }

      if (ResourceFileExists(fallbackName)) {
        destination.assign_owned(fallbackName);
      }
    }

    /**
     * Builds one `scfa::RRef` lane for an `RMeshBlueprint*` and writes it into
     * caller-provided storage.
     */
    [[nodiscard]] scfa::RRef* BuildMeshBlueprintRef(
      scfa::RRef* const out,
      RMeshBlueprint* const object
    )
    {
      SCFA_ASSERT(out != nullptr);
      if (!out) {
        return nullptr;
      }

      scfa::RRef temp{};
      temp = scfa::MakeRRef<moho::RMeshBlueprint>(object);
      out->mObj = temp.mObj;
      out->mType = temp.mType;
      return out;
    }

  } // namespace

  scfa::RType* RMeshBlueprint::sType = nullptr;

  /**
   * Forwards to `RBlueprint` base ctor; member defaults are supplied by the
   * in-class initializers so the body is otherwise empty.
   */
  RMeshBlueprint::RMeshBlueprint(
    RRuleGameRules* const owner,
    const RResId& resId
  )
    : RBlueprint(owner, resId)
  {}

  /**
   * Nothing of its own: `~vector<RMeshBlueprintLOD>` runs on `mLods` and the
   * `RBlueprint` base destructor chains after it, both emitted by MSVC.
   */
  RMeshBlueprint::~RMeshBlueprint() = default;

  /**
   * Default-initializes one mesh LOD descriptor with empty string lanes,
   * default cutoff, and disabled bool flags.
   */
  RMeshBlueprintLOD::RMeshBlueprintLOD()
    : mMeshName()
    , mAlbedoName()
    , mNormalsName()
    , mSpecularName()
    , mLookupName()
    , mSecondaryName()
    , mShaderName()
    , mLodCutoff(1000.0f)
    , mScrolling(0)
    , mOcclude(0)
    , mSilhouette(0)
  {}

  /**
   * Copy-constructs one mesh LOD descriptor including all path string lanes
   * and scalar flags.
   */
  RMeshBlueprintLOD::RMeshBlueprintLOD(
    const RMeshBlueprintLOD& other
  )
    : mMeshName(other.mMeshName)
    , mAlbedoName(other.mAlbedoName)
    , mNormalsName(other.mNormalsName)
    , mSpecularName(other.mSpecularName)
    , mLookupName(other.mLookupName)
    , mSecondaryName(other.mSecondaryName)
    , mShaderName(other.mShaderName)
    , mLodCutoff(other.mLodCutoff)
    , mScrolling(other.mScrolling)
    , mOcclude(other.mOcclude)
    , mSilhouette(other.mSilhouette)
  {}

  /**
   * Releases the seven path-name lanes. The body is empty because the members do the work: the compiler destroys them
   * in reverse declaration order, from mShaderName back to mMeshName.
   */
  RMeshBlueprintLOD::~RMeshBlueprintLOD() = default;

  /**
   * Copy-assigns every field in-place via `std::string::assign(src, 0, npos)` for each of the 7 path lanes followed by
   * direct scalar copies for the cutoff float and the three boolean flags.
   */
  RMeshBlueprintLOD& RMeshBlueprintLOD::operator=(
    const RMeshBlueprintLOD& other
  )
  {
    if (this == &other) {
      return *this;
    }

    constexpr std::size_t kNoCount = static_cast<std::size_t>(-1);
    mMeshName.assign(other.mMeshName, 0u, kNoCount);
    mAlbedoName.assign(other.mAlbedoName, 0u, kNoCount);
    mNormalsName.assign(other.mNormalsName, 0u, kNoCount);
    mSpecularName.assign(other.mSpecularName, 0u, kNoCount);
    mLookupName.assign(other.mLookupName, 0u, kNoCount);
    mSecondaryName.assign(other.mSecondaryName, 0u, kNoCount);
    mShaderName.assign(other.mShaderName, 0u, kNoCount);

    mLodCutoff = other.mLodCutoff;
    mScrolling = other.mScrolling;
    mOcclude = other.mOcclude;
    mSilhouette = other.mSilhouette;
    return *this;
  }

  /**
   * Resolves mesh/material texture names for this LOD from source path and fallback naming rules (`_lod%d.scm`,
   * `_albedo.dds`, `_normalsTS.dds`, `_SpecTeam.dds`, `_lookup.dds`).
   */
  void RMeshBlueprintLOD::Init(
    const fa::string& sourcePath,
    const std::uint32_t lodIndex
  )
  {
    const std::string sourcePrefix = ExtractMeshFamilyPrefix(sourcePath.view());

    if (!mMeshName.empty()) {
      const fa::string completedPath = RES_CompletePath(mMeshName.c_str(), sourcePath.c_str());
      mMeshName.assign_owned(completedPath.view());
    } else {
      const std::string lodMeshName = sourcePrefix + "_lod" + std::to_string(lodIndex) + ".scm";
      if (ResourceFileExists(lodMeshName)) {
        mMeshName.assign_owned(lodMeshName);
      }
    }

    ResolveExplicitOrFallbackPath(mAlbedoName, sourcePath.view(), sourcePrefix + "_albedo.dds");

    ResolveExplicitOrFallbackPath(mNormalsName, sourcePath.view(), sourcePrefix + "_normalsTS.dds");

    ResolveExplicitOrFallbackPath(mSpecularName, sourcePath.view(), sourcePrefix + "_SpecTeam.dds");

    ResolveExplicitOrFallbackPath(mLookupName, sourcePath.view(), sourcePrefix + "_lookup.dds");
  }

  /**
   * Returns cached reflection descriptor for `RMeshBlueprint`.
   */
  scfa::RType* RMeshBlueprint::GetClass() const
  {
    return scfa::RTypeOf<RMeshBlueprint>();
  }

  /**
   * Packs `{this, GetClass()}` as a reflection reference handle.
   */
  scfa::RRef RMeshBlueprint::GetDerivedObjectRef()
  {
    scfa::RRef out{};
    (void)BuildMeshBlueprintRef(&out, this);
    return out;
  }

  /**
   * Initializes each LOD entry using blueprint source-path derived rules.
   */
  void RMeshBlueprint::OnInitBlueprint()
  {
    RMeshBlueprintLOD* const begin = mLods.begin();
    if (!begin) {
      return;
    }

    std::uint32_t lodIndex = 0;
    for (RMeshBlueprintLOD* lod = begin; lod != mLods.end(); ++lod, ++lodIndex) {
      lod->Init(mSource, lodIndex);
    }
  }

  /**
   * Iterates LOD entries in order, dispatches each non-empty `mMeshName` through `RES_GetResource` against the cached
   * `RScmResource` reflection type, and returns the first lock that produced a live `RScmResource`.
   */
  std::shared_ptr<RScmResource> RMeshBlueprint::GetMesh() const
  {
    for (const RMeshBlueprintLOD& lod : mLods) {
      if (lod.mMeshName.empty()) {
        continue;
      }

      // Each candidate path goes through the shared `GetModel` resource lane,
      // which owns the cached-RType resolution.
      if (std::shared_ptr<RScmResource> resource = GetModel(lod.mMeshName.c_str(), nullptr); resource) {
        return resource;
      }
    }

    return std::shared_ptr<RScmResource>{};
  }
} // namespace moho

namespace moho
{
  void RMeshBlueprint::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    RRuleGameRules* rules = nullptr;
    const scfa::RRef owner{};
    archive.ReadPointer(&rules, &owner);
    fa::string id;
    archive.ReadString(&id);
    RResId resId{};
    scfa::STR_CopyFilename(&resId.name, &id);
    result.SetOwned(scfa::MakeRRef(rules->GetMeshBlueprint(resId)), 1u);
  }

  void RMeshBlueprint::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WritePointer(mOwner, scfa::TrackedPointerState::Unowned, scfa::RRef{});
    archive.WriteString(&mBlueprintId);
    result.SetOwned(1u);
  }

  struct RMeshBlueprintSaveConstruct : scfa::SerSaveConstructHelper<RMeshBlueprint>
  {};

  struct RMeshBlueprintConstruct : scfa::SerConstructHelper<RMeshBlueprint>
  {};
} // namespace moho

namespace
{
  moho::RMeshBlueprintSaveConstruct gRMeshBlueprintSaveConstruct;

  moho::RMeshBlueprintConstruct gRMeshBlueprintConstruct;
} // namespace
