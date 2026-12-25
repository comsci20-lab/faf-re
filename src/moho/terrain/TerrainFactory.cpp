// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/terrain/TerrainFactory.h"

#include <new>

#include "scfa/core/utils/SharedPtrUtils.h"
#include "scfa/core/utils/Logging.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/terrain/HighFidelityTerrain.h"
#include "moho/terrain/LowFidelityTerrain.h"
#include "moho/terrain/MediumFidelityTerrain.h"

namespace moho
{
  namespace
  {
    // It used to be modelled here as `InitializeIRenTerrainVTableReturnLane`
    // over an `IRenTerrain` layout stand-in, whose vtable pointer was forged by
    // taking the vptr of an unrelated local probe class -- so had anything ever
    // called it, it would have installed the wrong vtable.

    template <typename T>
    [[nodiscard]] TerrainCommon* AllocateTerrainNoThrow()
    {
      void* const storage = ::operator new(sizeof(T), std::nothrow);
      if (storage == nullptr) {
        return nullptr;
      }

      return new (storage) T();
    }
  } // namespace

  /**
   * Allocates one terrain renderer variant from `graphics_Fidelity`,
   * logs the selected fidelity path, and returns the constructed base pointer.
   */
  TerrainCommon* IRenTerrain::Create()
  {
    TerrainCommon* result = nullptr;
    const char* selectedPath = nullptr;

    if (graphics_Fidelity == kLowTerrainFidelity) {
      result = AllocateTerrainNoThrow<LowFidelityTerrain>();
      selectedPath = "building low fidelity terrain";
    } else if (graphics_Fidelity == kMediumTerrainFidelity) {
      result = AllocateTerrainNoThrow<MediumFidelityTerrain>();
      selectedPath = "building medium fidelity terrain";
    } else if (graphics_Fidelity == kHighTerrainFidelity) {
      result = AllocateTerrainNoThrow<HighFidelityTerrain>();
      selectedPath = "building high fidelity terrain";
    } else {
      return nullptr;
    }

    scfa::Logf(selectedPath);
    return result;
  }

  /**
   * Runs the IRenTerrain destructor lane and conditionally frees the object
   * storage when the delete flag requests heap release.
   */
  IRenTerrain* IRenTerrain::DeleteWithFlag(
    IRenTerrain* const object,
    const std::uint8_t deleteFlags
  ) noexcept
  {
    object->~IRenTerrain();
    if ((deleteFlags & 0x1u) != 0u) {
      ::operator delete(object);
    }
    return object;
  }
} // namespace moho

// Moved from scfa/core/utils/BoostWrappers.cpp (plan WPL.4): it deletes a render terrain.
