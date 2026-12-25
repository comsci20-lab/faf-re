// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/gal/Matrix.h"

namespace scfa::gal
{
  /**
   * One mesh vertex together with the per-instance values that ride with it:
   * what a `MeshFormatter` packs into the backend's vertex streams (the
   * formatters' source file is gpggal's `MeshVertex.cpp`).
   *
   * Moho fills it in two halves. `HardwareMeshBatch::Initialize` copies each
   * SCM vertex into the geometry fields and packs stream 0;
   * `HardwareMeshBatch::FillBatch` fills the instance fields per drawn mesh and
   * packs stream 1. Each field is named for the shader input it feeds - the
   * D3D10 input layouts of vertex formats 14-16 spell those semantics out.
   */
  struct MeshVertex
  {
    std::uint8_t instanceIndex = 0; // instance TEXCOORD5.x
    std::uint8_t pad01_03[3]{};
    float meshColor = 0.0f;           // instance TEXCOORD7
    std::int32_t color = 0;           // instance COLOR0
    float shaderTime = 0.0f;          // instance TEXCOORD6.x
    Matrix transform{};               // instance TEXCOORD1-4 (rows 0-3, x/y/z)
    std::uint8_t bonePaletteBase = 0; // instance TEXCOORD5.y
    std::uint8_t boneIndices[4]{};    // BLENDINDICES0-3
    std::uint8_t pad55_57[3]{};
    float position[3]{};               // POSITION (w = 1)
    float position1[3]{};              // POSITION1, format 16's per-vertex second stream
    float normal[3]{};                 // NORMAL
    float binormal[3]{};               // BINORMAL
    float tangent[3]{};                // TANGENT
    float texCoord0[2]{};              // TEXCOORD0.xy
    float texCoord1[2]{};              // TEXCOORD0.zw
    std::uint8_t useSecondaryData = 0; // +0xA4 instance TEXCOORD5.w (packed as 0x00/0xFF)
    std::uint8_t padA5_A7[3]{};
    float scroll[2]{};         // instance TEXCOORD6.zw
    std::uint8_t dissolve = 0; // instance TEXCOORD5.z
    std::uint8_t padB1_B3[3]{};
    float parameter = 0.0f; // instance TEXCOORD6.y
  };

  /**
   * Vertex format 14, stream 0: the full-precision geometry record the plain
   * hardware formatters write (stride 0x48).
   */
  struct HardwareVertex
  {
    float position[4];           // POSITION
    float normal[3];             // NORMAL
    float tangent[3];            // TANGENT
    float binormal[3];           // BINORMAL
    float texCoords[4];          // TEXCOORD0
    std::uint8_t boneIndices[4]; // BLENDINDICES0-3
  };

  static_assert(offsetof(HardwareVertex, normal) == 0x10, "HardwareVertex::normal offset must be 0x10");
  static_assert(offsetof(HardwareVertex, tangent) == 0x1C, "HardwareVertex::tangent offset must be 0x1C");
  static_assert(offsetof(HardwareVertex, binormal) == 0x28, "HardwareVertex::binormal offset must be 0x28");
  static_assert(offsetof(HardwareVertex, texCoords) == 0x34, "HardwareVertex::texCoords offset must be 0x34");
  static_assert(offsetof(HardwareVertex, boneIndices) == 0x44, "HardwareVertex::boneIndices offset must be 0x44");
  static_assert(sizeof(HardwareVertex) == 0x48, "HardwareVertex size must be 0x48");

  /**
   * Added in our engine implementation: the gal vertex format of `PackedHardwareVertex`.
   * Stream 1 is format 14's.
   */
  inline constexpr std::uint32_t kPackedHardwareVertexFormat = 23U;

  /**
   * Added in our engine implementation (ren_MeshPackedVertices): stream 0 at half the size of
   * `HardwareVertex`, in formats the card unpacks to the floats the shaders declare. Only for a mesh
   * whose values fit: unit directions, and texture coordinates from 0 to 1.
   */
  struct PackedHardwareVertex
  {
    float position[3];           // POSITION (R32G32B32_FLOAT; the shaders read a float3)
    std::int8_t normal[4];       // NORMAL (R8G8B8A8_SNORM)
    std::int8_t tangent[4];      // TANGENT
    std::int8_t binormal[4];     // BINORMAL
    std::uint16_t texCoords[4];  // TEXCOORD0 (R16G16B16A16_UNORM)
    std::uint8_t boneIndices[4]; // BLENDINDICES0-3
  };

  static_assert(
    offsetof(PackedHardwareVertex, texCoords) == 0x18,
    "PackedHardwareVertex::texCoords offset must be 0x18"
  );
  static_assert(
    offsetof(PackedHardwareVertex, boneIndices) == 0x20,
    "PackedHardwareVertex::boneIndices offset must be 0x20"
  );
  static_assert(sizeof(PackedHardwareVertex) == 0x24, "PackedHardwareVertex size must be 0x24");

  /**
   * Added in our engine implementation: the gal vertex format of `PackedWideUvHardwareVertex`.
   * Stream 1 is format 14's.
   */
  inline constexpr std::uint32_t kPackedWideUvHardwareVertexFormat = 24U;

  /**
   * Added in our engine implementation (ren_MeshPackedVertices): `PackedHardwareVertex` with the
   * texture coordinates kept as floats, for a mesh with unit directions whose texture coordinates
   * leave 0 to 1 (map borders, tiled panels). 44 bytes instead of 72, and every texture coordinate
   * exact.
   */
  struct PackedWideUvHardwareVertex
  {
    float position[3];           // POSITION (R32G32B32_FLOAT)
    std::int8_t normal[4];       // NORMAL (R8G8B8A8_SNORM)
    std::int8_t tangent[4];      // TANGENT
    std::int8_t binormal[4];     // BINORMAL
    float texCoords[4];          // TEXCOORD0 (R32G32B32A32_FLOAT)
    std::uint8_t boneIndices[4]; // BLENDINDICES0-3
  };

  static_assert(
    offsetof(PackedWideUvHardwareVertex, texCoords) == 0x18,
    "PackedWideUvHardwareVertex::texCoords offset must be 0x18"
  );
  static_assert(
    offsetof(PackedWideUvHardwareVertex, boneIndices) == 0x28,
    "PackedWideUvHardwareVertex::boneIndices offset must be 0x28"
  );
  static_assert(sizeof(PackedWideUvHardwareVertex) == 0x2C, "PackedWideUvHardwareVertex size must be 0x2C");

  /**
   * Vertex format 14, stream 1: the full-precision per-instance record
   * (stride 0x4C).
   */
  struct HardwareVertexInstance
  {
    float transform[4][3];      // TEXCOORD1-4
    std::uint8_t instanceIndex; // TEXCOORD5 (R8G8B8A8_UINT)
    std::uint8_t bonePaletteBase;
    std::uint8_t dissolve;
    std::uint8_t secondaryDataMask;
    float shaderTime; // TEXCOORD6
    float parameter;
    float scroll[2];
    std::int32_t color; // COLOR0
    float meshColor;    // TEXCOORD7
  };

  static_assert(
    offsetof(HardwareVertexInstance, instanceIndex) == 0x30,
    "HardwareVertexInstance::instanceIndex offset must be 0x30"
  );
  static_assert(
    offsetof(HardwareVertexInstance, shaderTime) == 0x34,
    "HardwareVertexInstance::shaderTime offset must be 0x34"
  );
  static_assert(offsetof(HardwareVertexInstance, scroll) == 0x3C, "HardwareVertexInstance::scroll offset must be 0x3C");
  static_assert(offsetof(HardwareVertexInstance, color) == 0x44, "HardwareVertexInstance::color offset must be 0x44");
  static_assert(
    offsetof(HardwareVertexInstance, meshColor) == 0x48,
    "HardwareVertexInstance::meshColor offset must be 0x48"
  );
  static_assert(sizeof(HardwareVertexInstance) == 0x4C, "HardwareVertexInstance size must be 0x4C");

  /**
   * Vertex formats 15 and 16, stream 0: the half-precision geometry record
   * (stride 0x2C). Each vector is four halves; the formatters write the
   * first three.
   */
  struct Float16HardwareVertex
  {
    std::uint16_t position[4];   // POSITION
    std::uint16_t normal[4];     // NORMAL
    std::uint16_t tangent[4];    // TANGENT
    std::uint16_t binormal[4];   // BINORMAL
    std::uint16_t texCoords[4];  // TEXCOORD0
    std::uint8_t boneIndices[4]; // BLENDINDICES0-3
  };

  static_assert(offsetof(Float16HardwareVertex, normal) == 0x08, "Float16HardwareVertex::normal offset must be 0x08");
  static_assert(offsetof(Float16HardwareVertex, tangent) == 0x10, "Float16HardwareVertex::tangent offset must be 0x10");
  static_assert(
    offsetof(Float16HardwareVertex, binormal) == 0x18,
    "Float16HardwareVertex::binormal offset must be 0x18"
  );
  static_assert(
    offsetof(Float16HardwareVertex, texCoords) == 0x20,
    "Float16HardwareVertex::texCoords offset must be 0x20"
  );
  static_assert(
    offsetof(Float16HardwareVertex, boneIndices) == 0x28,
    "Float16HardwareVertex::boneIndices offset must be 0x28"
  );
  static_assert(sizeof(Float16HardwareVertex) == 0x2C, "Float16HardwareVertex size must be 0x2C");

  /**
   * Vertex formats 15 and 16, per-instance stream: the transform stays full
   * precision, the four scalars go to halves (stride 0x44).
   */
  struct Float16HardwareVertexInstance
  {
    float transform[4][3];      // TEXCOORD1-4
    std::uint8_t instanceIndex; // TEXCOORD5 (R8G8B8A8_UNORM)
    std::uint8_t bonePaletteBase;
    std::uint8_t dissolve;
    std::uint8_t secondaryDataMask;
    std::uint16_t shaderTime; // TEXCOORD6
    std::uint16_t parameter;
    std::uint16_t scroll[2];
    std::int32_t color; // COLOR0
    float meshColor;    // TEXCOORD7
  };

  static_assert(
    offsetof(Float16HardwareVertexInstance, instanceIndex) == 0x30,
    "Float16HardwareVertexInstance::instanceIndex offset must be 0x30"
  );
  static_assert(
    offsetof(Float16HardwareVertexInstance, shaderTime) == 0x34,
    "Float16HardwareVertexInstance::shaderTime offset must be 0x34"
  );
  static_assert(
    offsetof(Float16HardwareVertexInstance, scroll) == 0x38,
    "Float16HardwareVertexInstance::scroll offset must be 0x38"
  );
  static_assert(
    offsetof(Float16HardwareVertexInstance, color) == 0x3C,
    "Float16HardwareVertexInstance::color offset must be 0x3C"
  );
  static_assert(
    offsetof(Float16HardwareVertexInstance, meshColor) == 0x40,
    "Float16HardwareVertexInstance::meshColor offset must be 0x40"
  );
  static_assert(sizeof(Float16HardwareVertexInstance) == 0x44, "Float16HardwareVertexInstance size must be 0x44");
} // namespace scfa::gal
