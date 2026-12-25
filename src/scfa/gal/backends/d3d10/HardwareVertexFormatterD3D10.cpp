// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Nothing here uses Direct3D 10: the formatter asks the active device for its vertex format, so
// Direct3D 11, 12 and Vulkan use it too, and the Linux client links this file (issue #255).
#include "scfa/gal/backends/d3d10/HardwareVertexFormatterD3D10.hpp"
#include "scfa/gal/backends/d3d10/D3D10MatrixRows.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"

namespace scfa::gal
{
  namespace
  {

    constexpr std::uint32_t kHardwareVertexFormatToken = 14U;
    constexpr std::uint32_t kHardwareVertexStrideBase = 0x48U;
  } // namespace

  /**
   * Initializes one D3D10 hardware-vertex formatter wrapper.
   */
  HardwareVertexFormatterD3D10::HardwareVertexFormatterD3D10() = default;

  /**
   * Nothing of its own; reinstalls the base `MeshFormatter` vtable.
   */
  HardwareVertexFormatterD3D10::~HardwareVertexFormatterD3D10() = default;

  /**
   * Returns the active device context's hardware-instancing flag. Unlike the
   * D3D9 formatters it ignores the `mesh_Rebatch` switches.
   */
  bool HardwareVertexFormatterD3D10::AllowMeshInstancing()
  {
    return Device::GetInstance()->GetDeviceContext()->mHWBasedInstancing;
  }

  /**
   * Creates vertex format 14 on the active device.
   */
  std::shared_ptr<VertexFormat> HardwareVertexFormatterD3D10::CreateVertexFormat(
    const std::int32_t layoutVariant
  )
  {
    static_cast<void>(layoutVariant);
    return Device::GetInstance()->CreateVertexFormat(kHardwareVertexFormatToken);
  }

  /**
   * Returns packed hardware-vertex stride for the requested stream class.
   */
  std::uint32_t HardwareVertexFormatterD3D10::GetVertexStride(
    const std::int32_t streamClass,
    const std::int32_t sizeVariant
  )
  {
    static_cast<void>(sizeVariant);
    return kHardwareVertexStrideBase + ((streamClass != 0) ? 4U : 0U);
  }

  /**
   * Packs one mesh vertex into vertex format 14: the geometry record for
   * stream class 0 (position with w = 1), the instance record otherwise.
   */
  void HardwareVertexFormatterD3D10::WriteFormattedVertex(
    const std::int32_t streamClass,
    void* const destinationVertex,
    const MeshVertex& source,
    const std::int32_t writeVariant
  )
  {
    static_cast<void>(writeVariant);

    if (streamClass != 0) {
      auto& destination = *static_cast<HardwareVertexInstance*>(destinationVertex);
      destination.instanceIndex = source.instanceIndex;
      destination.color = source.color;
      destination.shaderTime = source.shaderTime;
      static_cast<void>(CopyMatrix4x3Rows(
        destination.transform[0],
        destination.transform[1],
        destination.transform[2],
        destination.transform[3],
        source.transform
      ));
      destination.bonePaletteBase = source.bonePaletteBase;
      destination.secondaryDataMask = (source.useSecondaryData != 0U) ? static_cast<std::uint8_t>(0xFFU) : 0U;
      destination.scroll[0] = source.scroll[0];
      destination.scroll[1] = source.scroll[1];
      destination.dissolve = source.dissolve;
      destination.parameter = source.parameter;
      destination.meshColor = source.meshColor;
      return;
    }

    auto& destination = *static_cast<HardwareVertex*>(destinationVertex);
    destination.boneIndices[0] = source.boneIndices[0];
    destination.boneIndices[1] = source.boneIndices[1];
    destination.boneIndices[2] = source.boneIndices[2];
    destination.boneIndices[3] = source.boneIndices[3];
    destination.position[0] = source.position[0];
    destination.position[1] = source.position[1];
    destination.position[2] = source.position[2];
    destination.position[3] = 1.0f;
    destination.normal[0] = source.normal[0];
    destination.normal[1] = source.normal[1];
    destination.normal[2] = source.normal[2];
    destination.binormal[0] = source.binormal[0];
    destination.binormal[1] = source.binormal[1];
    destination.binormal[2] = source.binormal[2];
    destination.tangent[0] = source.tangent[0];
    destination.tangent[1] = source.tangent[1];
    destination.tangent[2] = source.tangent[2];
    destination.texCoords[0] = source.texCoord0[0];
    destination.texCoords[1] = source.texCoord0[1];
    destination.texCoords[2] = source.texCoord1[0];
    destination.texCoords[3] = source.texCoord1[1];
  }
} // namespace scfa::gal
