// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Nothing here uses Direct3D 10: the formatter asks the active device for its vertex format, so
// Direct3D 11, 12 and Vulkan use it too, and the Linux client links this file (issue #255).
#include "scfa/gal/backends/d3d10/Float16HardwareVertexFormatterD3D10.hpp"
#include "scfa/gal/backends/d3d10/D3D10MatrixRows.h"
#include "scfa/gal/Device.hpp"
#include "scfa/gal/DeviceContext.hpp"
#include "scfa/gal/HalfFloat.h"

namespace scfa::gal
{
  namespace
  {
    constexpr std::uint32_t kFloat16VertexFormatToken = 15U;
    constexpr std::uint32_t kFloat16VertexStrideStream0 = 0x2CU;
    constexpr std::uint32_t kFloat16VertexStrideStream1 = 0x44U;
  } // namespace

  /**
   * Initializes one D3D10 float16 hardware-vertex formatter wrapper.
   */
  Float16HardwareVertexFormatterD3D10::Float16HardwareVertexFormatterD3D10() = default;

  /**
   * Nothing of its own; reinstalls the base `MeshFormatter` vtable.
   */
  Float16HardwareVertexFormatterD3D10::~Float16HardwareVertexFormatterD3D10() = default;

  /**
   * Needs both of the active device context's flags, hardware instancing
   * and float16; ignores the `mesh_Rebatch` switches.
   */
  bool Float16HardwareVertexFormatterD3D10::AllowMeshInstancing()
  {
    const DeviceContext* const context = Device::GetInstance()->GetDeviceContext();
    return context->mHWBasedInstancing && context->mSupportsFloat16;
  }

  /**
   * Creates vertex format 15 on the active device. Unlike the D3D9 float16
   * formatter it never picks 16: `layoutVariant` is ignored.
   */
  std::shared_ptr<VertexFormat> Float16HardwareVertexFormatterD3D10::CreateVertexFormat(
    const std::int32_t layoutVariant
  )
  {
    static_cast<void>(layoutVariant);
    return Device::GetInstance()->CreateVertexFormat(kFloat16VertexFormatToken);
  }

  /**
   * Returns float16 packed stride for the requested stream class.
   */
  std::uint32_t Float16HardwareVertexFormatterD3D10::GetVertexStride(
    const std::int32_t streamClass,
    const std::int32_t sizeVariant
  )
  {
    static_cast<void>(sizeVariant);
    return (streamClass != 0) ? kFloat16VertexStrideStream1 : kFloat16VertexStrideStream0;
  }

  /**
   * Packs the instance half of one mesh vertex into the format 15 instance record (half-precision scalars). The body
   * never looks at `streamClass` or `writeVariant` - the D3D10 float16 formatter only ever writes the instance stream.
   */
  void Float16HardwareVertexFormatterD3D10::WriteFormattedVertex(
    const std::int32_t streamClass,
    void* const destinationVertex,
    const MeshVertex& source,
    const std::int32_t writeVariant
  )
  {
    static_cast<void>(streamClass);
    static_cast<void>(writeVariant);

    auto& destination = *static_cast<Float16HardwareVertexInstance*>(destinationVertex);
    destination.instanceIndex = source.instanceIndex;
    destination.color = source.color;
    destination.shaderTime = FloatToHalf(source.shaderTime);
    static_cast<void>(CopyMatrix4x3Rows(
      destination.transform[0],
      destination.transform[1],
      destination.transform[2],
      destination.transform[3],
      source.transform
    ));
    destination.bonePaletteBase = source.bonePaletteBase;
    destination.secondaryDataMask = (source.useSecondaryData != 0U) ? static_cast<std::uint8_t>(0xFFU) : 0U;
    destination.scroll[1] = FloatToHalf(source.scroll[1]);
    destination.scroll[0] = FloatToHalf(source.scroll[0]);
    destination.dissolve = source.dissolve;
    destination.parameter = FloatToHalf(source.parameter);
    destination.meshColor = source.meshColor;
  }
} // namespace scfa::gal
