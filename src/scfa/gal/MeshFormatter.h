// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <memory>
#include "scfa/gal/MeshVertex.h"

namespace scfa::gal
{
  class VertexFormat;

  /**
   * Packs `MeshVertex` records into one backend's hardware vertex layout.
   * There are four, a plain and a float16 one per backend, each a single
   * global; `GetHardwareVertexFormatter` picks the one the mesh batches use.
   */
  class MeshFormatter
  {
  public:
    /**
     * Reinstalls the base vtable. The four formatter destructors are the same
     * two instructions.
     */
    virtual ~MeshFormatter() = 0;

    /**
     * Reports whether this formatter can use the instancing-capable layout path.
     */
    [[nodiscard]] virtual bool AllowMeshInstancing() = 0;

    /**
     * Creates, on the active device, the vertex format this formatter's records are laid out in (Device slot 14).
     * `layoutVariant` selects format 16 over 15 on the D3D9 float16 formatter; the others ignore it.
     */
    [[nodiscard]] virtual std::shared_ptr<VertexFormat> CreateVertexFormat(std::int32_t layoutVariant) = 0;

    /**
     * Returns packed vertex stride for the requested source stream/variant.
     */
    [[nodiscard]] virtual std::uint32_t GetVertexStride(std::int32_t streamClass, std::int32_t sizeVariant) = 0;

    /**
     * Packs one half of `sourceVertex` into the vertex-buffer record at `destinationVertex`: the geometry fields for
     * stream class 0, the instance fields otherwise.
     */
    virtual void WriteFormattedVertex(
      std::int32_t streamClass,
      void* destinationVertex,
      const MeshVertex& sourceVertex,
      std::int32_t writeVariant
    ) = 0;

  protected:
    /**
     * Installs the base vtable and returns `this`.
     */
    MeshFormatter() = default;
  };

  static_assert(std::is_polymorphic<MeshFormatter>::value, "MeshFormatter must remain polymorphic");

  /**
   * Forgets the chosen hardware vertex formatter, so the next `GetHardwareVertexFormatter` chooses again.
   * `mesh_Rebatch` calls it after changing the instancing and float16 switches.
   */
  void ResetHardwareVertexFormatter();

  /**
   * Returns the hardware vertex formatter for the active device's API, choosing it on first use: the first of that
   * API's formatters (float16, then plain) whose `AllowMeshInstancing` passes, or null when none does.
   */
  [[nodiscard]] MeshFormatter* GetHardwareVertexFormatter();

  /**
   * True when the `mesh_Rebatch` instancing switch is on and the active device instances in hardware. Both D3D9
   * formatters require it, and the mesh batch factory only builds a hardware batch when it holds.
   */
  [[nodiscard]] bool MeshInstancingEnabled();

  /**
   * True when the `mesh_Rebatch` float16 switch is on and the active device
   * takes float16 vertex data. The D3D9 float16 formatter requires it.
   */
  [[nodiscard]] bool MeshFloat16Enabled();

  /**
   * The two `mesh_Rebatch` switches (instancing and float16). FAF defaults
   * float16 off while keeping instancing on. The console
   * command still writes them directly and then calls
   * `ResetHardwareVertexFormatter`.
   */
  extern std::uint8_t sMeshAllowInstancing;
  extern std::uint8_t sMeshAllowFloat16;
} // namespace scfa::gal
