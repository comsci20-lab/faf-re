// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/ai/IFormationInstance.h"
#include "moho/entity/Entity.h"
#include "moho/unit/Broadcaster.h"
#include "moho/unit/core/Unit.h"
#include "moho/math/Vector3.h"

namespace scfa
{
  class RType;
}

namespace scfa
{
  class ReadArchive;
  class WriteArchive;
} // namespace scfa

namespace moho
{
  struct RUnitBlueprint;
  struct SCoordsVec2;
  struct SOCellPos;

  /**
   * Transport-event enum consumed by IAiTransport broadcaster listeners.
   */
  enum EAiTransportEvent : std::int32_t
  {
    AITRANSPORTEVENT_LoadFailed = 0,
    AITRANSPORTEVENT_Load = 0,
    AITRANSPORTEVENT_Unload = 1,
  };

  /**
   * RTTI evidence:
   * - IAiTransport contains a broadcaster subobject
   *   (`Broadcaster<EAiTransportEvent>` in emitted RTTI).
   */
  class IAiTransport : public Broadcaster<EAiTransportEvent>
  {
  public:
    /**
     * Loads the `Broadcaster<EAiTransportEvent>` base.
     */
    void MemberDeserialize(scfa::ReadArchive* archive);

    /**
     * Saves the `Broadcaster<EAiTransportEvent>` base.
     */
    void MemberSerialize(scfa::WriteArchive* archive) const;

    /**
     * Initializes the transport interface vtable lane and resets broadcaster links to a self-linked sentinel state; the
     * second constructor lane is an equivalent alias.
     */
    IAiTransport();

    /**
     * Unlinks IAiTransport from its broadcaster chain and resets self-links.
     */
    virtual ~IAiTransport();

    virtual bool TransportIsAirStagingPlatform() const = 0;

    virtual bool TransportIsTeleporter() const = 0;

    virtual EntitySetTemplate<Unit> TransportGetLoadedUnits(bool includeFutureLoad) const = 0;

    virtual void TransportAddPickupUnits(const EntitySetTemplate<Unit>& units, SCoordsVec2 fallbackPos) = 0;

    virtual void TransportRemovePickupUnit(Unit* unit, bool clearReservation) = 0;

    virtual void TransportRemoveUnitReservation(Unit* unit) = 0;

    virtual unsigned int TransportGetPickupUnitCount() const = 0;

    virtual EntitySetTemplate<Unit> TransportGetPickupUnits() = 0;

    virtual bool TransportCanCarryUnit(Unit* unit) const = 0;

    virtual bool TransportHasSpaceFor(const RUnitBlueprint* unitBlueprint) = 0;

    /**
     * Reserves attach-bone slots for `unit` using `hookIndex`.
     */
    virtual bool TransportAssignSlot(Unit* unit, int hookIndex) = 0;

    virtual bool TransportAttachUnit(Unit* unit) = 0;

    /**
     * Detaches a transported `unit` from reserved transport bones.
     */
    virtual bool TransportDetachUnit(Unit* unit) = 0;

    virtual EntitySetTemplate<Unit> TransportDetachAllUnits(bool clearReservations) = 0;

    virtual bool TransportIsUnitAssignedForPickup(Unit* unit) const = 0;

    virtual SOCellPos TransportGetPickupUnitPos(Unit* unit) const = 0;

    virtual void TransportAtPickupPosition() = 0;

    virtual bool TransportIsReadyForUnit(Unit* unit) const = 0;

    virtual int TransportGetAttachBone(Unit* unit) const = 0;

    virtual SOCellPos TransportGetAttachPosition(Unit* unit) const = 0;

    virtual moho::math::Vector3f TransportGetAttachBonePosition(Unit* unit) const = 0;

    virtual VTransform TransportGetAttachBoneTransform(Unit* unit) const = 0;

    virtual moho::math::Vector3f TransportGetAttachFacing(Unit* unit) const = 0;

    virtual moho::math::Vector3f TransportGetPickupFacing() const = 0;

    virtual void TransportAddToStorage(Unit* unit) = 0;

    virtual void TransportRemoveFromStorage(Unit* unit, VTransform& outTransform) = 0;

    virtual EntitySetTemplate<Unit> TransportGetStoredUnits() const = 0;

    virtual bool TransportIsStoredUnit(Unit* unit) const = 0;

    virtual bool TransportHasAvailableStorage() const = 0;

    virtual int TransportReserveStorage(
      Unit* unit,
      moho::math::Vector3f& outPos,
      moho::math::Vector3f& outFacing,
      float& outDropDist
    ) = 0;

    virtual void TransportClearReservation(Unit* unit) = 0;

    virtual void TransportResetReservation() = 0;

    virtual void TransportUnreserveUnattachedSpots() = 0;

    virtual void TransportRemoveFromWaitingList(Unit* unit) = 0;

    virtual EntitySetTemplate<Unit> TransportGetUnitsWaitingForPickup() const = 0;

    virtual IFormationInstance* TransportGetWaitingFormation() const = 0;

    virtual void TransportGenerateWaitingFormationForUnits(const EntitySetTemplate<Unit>& units) = 0;

    virtual void TransportClearWaitingFormation() = 0;

    virtual void TranspotSetTeleportDest(Unit* beaconUnit) = 0;

    virtual moho::math::Vector3f TransportGetTeleportDest() const = 0;

    virtual Unit* TransportGetTeleportBeacon() const = 0;

    virtual bool TransportIsTeleportBeaconReady() const = 0;

  public:
    /**
     * Sync-only helper aliasing the runtime teleport-beacon getter.
     */
    [[nodiscard]]
    Unit* TransportGetTeleportBeaconForSync() const;

  public:
    static scfa::RType* sType;
  };

  /**
   * Allocates one `CAiTransportImpl` bound to `unit` and returns it through
   * the `IAiTransport` interface lane.
   */
  [[nodiscard]] IAiTransport* AI_CreateTransport(Unit* unit);

  /**
   * Registers the broadcaster reflection lane for `EAiTransportEvent` and
   * installs process-exit cleanup.
   */
  void register_RBroadcasterRType_EAiTransportEvent();

  /**
   * Registers the listener reflection lane for `EAiTransportEvent` and
   * installs process-exit cleanup.
   */
  void register_RListenerRType_EAiTransportEvent();

  /**
   * Registers `fa::vector<int>` reflection metadata and installs cleanup.
   */
  void register_RVectorType_int();

  /**
   * Registers `fa::vector<SAiReservedTransportBone>` reflection metadata and
   * installs cleanup.
   */
  void register_RVectorType_SAiReservedTransportBone();

  /**
   * Registers `fa::vector<SAttachPoint>` reflection metadata and installs
   * cleanup.
   */
  void register_RVectorType_SAttachPoint();
} // namespace moho
