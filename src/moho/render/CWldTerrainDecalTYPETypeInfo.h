// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/reflection/Reflection.h"

namespace moho
{
  /**
   * Models one `CWldTerrainDecal::TYPE` enum lane used by terrain decal RTTI.
   */
  enum EWldTerrainDecalType : std::int32_t
  {
    WldTerrainDecalType_Undefined = 0,
    WldTerrainDecalType_Albedo = 1,
    WldTerrainDecalType_Normals = 2,
    WldTerrainDecalType_WaterMask = 3,
    WldTerrainDecalType_WaterAlbedo = 4,
    WldTerrainDecalType_WaterNormals = 5,
    WldTerrainDecalType_Glow = 6,
    WldTerrainDecalType_NormalsAlpha = 7,
    WldTerrainDecalType_GlowMask = 8,
    WldTerrainDecalType_AlbedoXp = 9,
    WldTerrainDecalType_ForceDword = 0x7FFFFFFF,
  };

  /**
   * Owns reflected metadata for `CWldTerrainDecal::TYPE`.
   */
  class CWldTerrainDecalTYPETypeInfo final : public scfa::REnumType
  {
  public:
    /**
     * Preregisters the reflected `EWldTerrainDecalType` enum metadata.
     */
    CWldTerrainDecalTYPETypeInfo();

    /**
     * Scalar deleting-destructor lane for terrain decal type metadata.
     */
    ~CWldTerrainDecalTYPETypeInfo() override;

    /**
     * Returns the reflected type label for terrain decal type values.
     */
    [[nodiscard]] const char* GetName() const override;

    /**
     * Writes enum width, installs terrain decal type labels, and finalizes metadata.
     */
    void Init() override;

  private:
    /**
     * Registers the `CWldTerrainDecal::TYPE_` name/value map in reflected enum metadata.
     */
    void AddEnums();
  };

  /**
   * Constructs the static `CWldTerrainDecalTYPETypeInfo` descriptor in place and returns it; construction preregisters
   * `EWldTerrainDecalType` with the reflection registry.
   */
  [[nodiscard]] scfa::REnumType* preregister_CWldTerrainDecalTYPETypeInfo();
} // namespace moho
