// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/d3d/D3DSingletonCleanup.h"

#include <cstdint>

#include "moho/misc/ID3DDeviceResources.h"
#include "moho/render/ID3DVertexStream.h"
#include "moho/render/d3d/CD3DDevice.h"
#include "moho/render/d3d/CD3DIndexSheet.h"
#include "moho/render/d3d/CD3DVertexFormat.h"
#include "moho/render/d3d/CD3DVertexStream.h"

namespace moho
{
  /**
   * Owns the shared unit-quad vertex stream.
   */
  fa::auto_ptr<CD3DVertexStream> sVertexStream;

  /**
   * Owns the shared quad index sheet.
   */
  fa::auto_ptr<CD3DIndexSheet> sIndexSheet;

  /**
   * Creates one shared `CD3DVertexStream` holding 0x10000 vertices of `vertexFormat`, installs it into the
   * `sVertexStream` singleton slot (releasing any previous holder).
   */
  void func_CreateSharedVertexStream(
    CD3DVertexFormat* const vertexFormat
  )
  {
    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device->GetResources();
    sVertexStream.reset(resources->Func5(0u, 1, 0x10000, vertexFormat));

    constexpr int kQuadCount = 0x4000;
    auto* const mappedBase = static_cast<std::uint32_t*>(sVertexStream->Lock(0, kQuadCount, false, false));
    std::uint32_t* cursor = mappedBase + 5;
    for (int i = 0; i < kQuadCount; ++i) {
      cursor[-5] = 0u;
      cursor[-4] = 0u;
      cursor[-3] = 0x3F800000u; // 1.0f
      cursor[-2] = 0u;
      cursor[-1] = 0x3F800000u; // 1.0f
      cursor[0] = 0x3F800000u;  // 1.0f
      cursor[1] = 0u;
      cursor[2] = 0x3F800000u; // 1.0f
      cursor += 8;
    }
    sVertexStream->Unlock();
  }

  /**
   * Lazily creates the shared index sheet (0x18000 indices, static usage) via the device resources, swaps it into the
   * `sIndexSheet` singleton slot.
   */
  void func_InitSharedIndexSheet()
  {
    if (sIndexSheet.get() != nullptr) {
      return;
    }

    CD3DDevice* const device = D3D_GetDevice();
    ID3DDeviceResources* const resources = device->GetResources();
    sIndexSheet.reset(resources->CreateIndexSheet(false, 0x18000));

    const std::uint32_t indexByteSize = sIndexSheet->GetSize();
    std::int16_t* const base = sIndexSheet->Lock(0u, indexByteSize, false, false);

    constexpr unsigned int kQuadCount = 0x4000u;
    std::int16_t* cursor = base;
    for (unsigned int q = 0; q < kQuadCount; ++q) {
      const std::int16_t v0 = static_cast<std::int16_t>(4u * q);
      const std::int16_t v1 = static_cast<std::int16_t>(4u * q + 1u);
      const std::int16_t v2 = static_cast<std::int16_t>(4u * q + 2u);
      const std::int16_t v3 = static_cast<std::int16_t>(4u * q + 3u);
      cursor[0] = v0;
      cursor[1] = v1;
      cursor[2] = v2;
      cursor[3] = v0;
      cursor[4] = v2;
      cursor[5] = v3;
      cursor += 6;
    }
    sIndexSheet->Unlock();
  }

  /**
   * Returns the shared index sheet, initializing it first when the
   * singleton slot is still empty.
   */
  CD3DIndexSheet* func_GetSharedIndexSheet()
  {
    CD3DIndexSheet* const current = sIndexSheet.get();
    if (current != nullptr) {
      return current;
    }
    func_InitSharedIndexSheet();
    return sIndexSheet.get();
  }

} // namespace moho
