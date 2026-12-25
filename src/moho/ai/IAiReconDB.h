// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/containers/Rect2.h"
#include "scfa/core/utils/SharedPtrUtils.h"
#include "legacy/containers/Vector.h"
#include "moho/math/Box3.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace moho
{
  class CIntelGrid;
  class Entity;
  class ReconBlip;
  class Unit;
  template <class T>
  class EntitySetTemplate;

  /**
   * Bitmask describing current reconnaissance knowledge for one contact.
   */
  enum EReconFlags : std::int32_t
  {
    RECON_None = 0x00,
    RECON_Radar = 0x01,
    RECON_Sonar = 0x02,
    RECON_Omni = 0x04,
    RECON_LOSNow = 0x08,
    RECON_LOSEver = 0x10,
    RECON_KnownFake = 0x20,
    RECON_MaybeDead = 0x40,

    RECON_RadarSonar = RECON_Radar | RECON_Sonar,
    RECON_AnyPing = RECON_Radar | RECON_Sonar | RECON_Omni,
    RECON_Exposed = RECON_Omni | RECON_LOSNow | RECON_LOSEver,
    RECON_AnySense = RECON_Radar | RECON_Sonar | RECON_Omni | RECON_LOSNow,
  };

  class IAiReconDB
  {
  public:
    /**
     * Initializes one IAiReconDB interface subobject vtable lane.
     */
    IAiReconDB();

    /**
     * Runs the non-deleting interface destructor body.
     */
    virtual ~IAiReconDB();

    virtual void ReconTick(int dTicks) = 0;

    virtual void ReconRefresh() = 0;

    [[nodiscard]]
    virtual EReconFlags ReconCanDetect(const moho::Rect2<int>& rect, float y, int oldFlags) const = 0;

    [[nodiscard]]
    virtual EReconFlags ReconCanDetect(const moho::math::Vector3f& pos, int oldFlags) const = 0;

    virtual void ReconGetBlips(const moho::math::Box3f& box, scfa::core::FastVector<Entity*>* outBlips) const = 0;

    virtual void ReconGetBlips(
      const moho::math::Vector3f& center,
      float radius,
      scfa::core::FastVector<Entity*>* outBlips
    ) const = 0;

    [[nodiscard]]
    virtual const fa::vector<ReconBlip*>& ReconGetBlips() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetVisionGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetWaterGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetRadarGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetSonarGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetOmniGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetRCIGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetSCIGrid() const = 0;

    [[nodiscard]]
    virtual std::shared_ptr<CIntelGrid> ReconGetVCIGrid() const = 0;

    virtual void ReconSetFogOfWar(bool enabled) = 0;

    [[nodiscard]]
    virtual bool ReconGetFogOfWar() const = 0;

    virtual void UpdateSimChecksum();

    [[nodiscard]]
    virtual ReconBlip* ReconGetBlip(Unit* unit) const = 0;

    [[nodiscard]]
    virtual EntitySetTemplate<Entity> ReconGetJamingBlips(Unit* unit) = 0;

    virtual void ReconFlushBlipsInRect(const moho::Rect2<int>& rect) = 0;

  public:
    static scfa::RType* sType;
  };
} // namespace moho
