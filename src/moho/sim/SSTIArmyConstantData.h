// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include <memory>
#include "../../legacy/containers/String.h"
#include "scfa/core/reflection/Reflection.h"

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  class CIntelGrid;

  /**
   * Constant/identity payload for army sync state (the first part of the IArmy subobject).
   */
  struct SSTIArmyConstantData
  {
    static scfa::RType* sType;

    /**
     * Initializes fixed army identity lanes, zeroes civilian state, and clears
     * all tracked intel-grid shared-pointer lanes.
     */
    SSTIArmyConstantData();

    /**
     * Clones fixed identity/string lanes and all eight tracked shared
     * `CIntelGrid` pointer lanes from one source payload.
     */
    SSTIArmyConstantData(const SSTIArmyConstantData& other);

    /**
     * Releases shared intel-grid lanes and tears down owned name strings in
     * reverse member order.
     */
    ~SSTIArmyConstantData();

    /**
     * Serializes fixed army identity lanes and all eight tracked shared
     * `CIntelGrid` pointer lanes to a write archive.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Reads `mArmyIndex` (uint), `mArmyName`, `mPlayerName`, `mIsCivilian`, then eight tracked-shared `CIntelGrid`
     * pointers from a read archive in field-declaration order.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    std::int32_t mArmyIndex;
    fa::string mArmyName;
    fa::string mPlayerName;
    std::uint8_t mIsCivilian;
    std::shared_ptr<CIntelGrid> mVisionReconGrid;
    std::shared_ptr<CIntelGrid> mWaterReconGrid;
    std::shared_ptr<CIntelGrid> mRadarReconGrid;
    std::shared_ptr<CIntelGrid> mSonarReconGrid;
    std::shared_ptr<CIntelGrid> mOmniReconGrid;
    std::shared_ptr<CIntelGrid> mRciReconGrid;
    std::shared_ptr<CIntelGrid> mSciReconGrid;
    std::shared_ptr<CIntelGrid> mVciReconGrid;
  };

  /**
   * Assigns one `SSTIArmyConstantData` payload from `source` into `destination` and returns the destination pointer.
   * `UserArmy`'s constructor uses this to stamp the sim-supplied constant data over its payload base.
   */
  SSTIArmyConstantData* AssignArmyConstantData(const SSTIArmyConstantData& source, SSTIArmyConstantData* destination);

  /**
   * Reflection serializer for the distinct `EntId` descriptor.
   */
  class EntIdSerializer : public scfa::SerHelperBase
  {
  public:
    /**
     * Default-constructs the `scfa::SerHelperBase` base and binds the
     * load/save callback fields.
     */
    EntIdSerializer();

    /**
     * Unlinks this helper node from whatever intrusive list it currently
     * sits in and restores a self-linked sentinel state.
     */
    ~EntIdSerializer();

    /**
     * Reads the raw `EntId` value directly through the archive.
     */
    static void Deserialize(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Writes the raw `EntId` value directly through the archive.
     */
    static void Serialize(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Binds load/save serializer callbacks into the original distinct class RTTI, represented by EntIdValue while
     * engine callsites use integer aliases. The per-type cache must not resolve int's descriptor.
     */
    void Init() override;

  public:
    scfa::RType::load_func_t mLoadCallback;
    scfa::RType::save_func_t mSaveCallback;
  };
} // namespace moho
