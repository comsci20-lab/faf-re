// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/Broadcaster.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/utils/Global.h"
#include "moho/misc/Listener.h"
#include "moho/unit/ECommandEvent.h"
#include "moho/unit/EUnitCommandQueueStatus.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  void SaveBroadcasterListenerChainEUnitCommandQueueStatus(
    WriteArchive* archive,
    void* objectPtr,
    int version,
    RRef* ownerRef
  );
} // namespace scfa

namespace
{

  /**
   * Resolves and caches the reflected runtime type for `ECommandEvent`.
   */
  [[nodiscard]] scfa::RType* ResolveECommandEventTypeCachePrimary()
  {
    return scfa::RTypeOf<moho::ECommandEvent>();
  }

  class RBroadcasterRType_ECommandEvent final : public scfa::RType
  {
  public:
    ~RBroadcasterRType_ECommandEvent() override;

    /**
     * Deserializes one intrusive `Broadcaster<ECommandEvent>` lane by reading listener pointers until a null sentinel
     * and relinking each listener node into the broadcaster ring.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Serializes one intrusive `Broadcaster<ECommandEvent>` lane by writing each linked listener pointer as `UNOWNED`
     * and terminating with one null pointer record.
     */
    static void SerSave(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Builds `Broadcaster<ECommandEvent>` once from the reflected
     * `ECommandEvent` descriptor's name and returns it.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName =
        scfa::STR_Printf("Broadcaster<%s>", ResolveECommandEventTypeCachePrimary()->GetName());
      return sName.c_str();
    }

    void Init() override
    {
      size_ = sizeof(moho::Broadcaster<moho::ECommandEvent>);
      version_ = 1;
      serLoadFunc_ = &RBroadcasterRType_ECommandEvent::SerLoad;
      serSaveFunc_ = &RBroadcasterRType_ECommandEvent::SerSave;
      Finish();
    }
  };

  class RBroadcasterRType_EUnitCommandQueueStatus final : public scfa::RType
  {
  public:
    /**
     * Deserializes one intrusive `Broadcaster<EUnitCommandQueueStatus>` lane by reading listener pointers until a null
     * sentinel and relinking each listener node into the broadcaster ring.
     */
    static void SerLoad(scfa::ReadArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

    /**
     * Tears down one broadcaster-status type-info descriptor and releases
     * inherited `scfa::RType` reflection storage lanes.
     */
    ~RBroadcasterRType_EUnitCommandQueueStatus() override;

    /**
     * Builds `Broadcaster<EUnitCommandQueueStatus>` once from the reflected
     * `EUnitCommandQueueStatus` descriptor's name and returns it.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName =
        scfa::STR_Printf("Broadcaster<%s>", scfa::RTypeOf<moho::EUnitCommandQueueStatus>()->GetName());
      return sName.c_str();
    }

    /**
     * Binds serializer load/save callback lanes and version metadata for
     * `Broadcaster<EUnitCommandQueueStatus>` reflection.
     */
    void Init() override
    {
      size_ = sizeof(moho::Broadcaster<moho::EUnitCommandQueueStatus>);
      version_ = 1;
      serLoadFunc_ = &RBroadcasterRType_EUnitCommandQueueStatus::SerLoad;
      serSaveFunc_ = &scfa::SaveBroadcasterListenerChainEUnitCommandQueueStatus;
    }
  };

  class RListenerRType_ECommandEvent final : public scfa::RType
  {
  public:
    /**
     * Builds `Listener<ECommandEvent>` once from the reflected
     * `ECommandEvent` descriptor's name and returns it.
     */
    [[nodiscard]] const char* GetName() const override;

    void Init() override
    {
      size_ = sizeof(moho::Listener<moho::ECommandEvent>);
      Finish();
    }
  };

  class RListenerRType_EUnitCommandQueueStatus final : public scfa::RType
  {
  public:
    /**
     * Tears down one listener-status type-info descriptor and releases
     * inherited `scfa::RType` reflection storage lanes.
     */
    ~RListenerRType_EUnitCommandQueueStatus() override;

    /**
     * Builds `Listener<EUnitCommandQueueStatus>` once from the reflected
     * `EUnitCommandQueueStatus` descriptor's name and returns it.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName =
        scfa::STR_Printf("Listener<%s>", scfa::RTypeOf<moho::EUnitCommandQueueStatus>()->GetName());
      return sName.c_str();
    }

    void Init() override
    {
      size_ = sizeof(moho::Listener<moho::EUnitCommandQueueStatus>);
      Finish();
    }
  };

  /**
   * Clears reflected base/field vector lanes for one `RBroadcasterRType_ECommandEvent` instance while preserving outer
   * storage ownership.
   */
  void DestroyBroadcasterCommandEventRTypeBody(
    RBroadcasterRType_ECommandEvent* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  RBroadcasterRType_ECommandEvent::~RBroadcasterRType_ECommandEvent()
  {
    DestroyBroadcasterCommandEventRTypeBody(this);
  }

  /**
   * Tears down one broadcaster-status type-info descriptor and releases
   * inherited `scfa::RType` reflection storage lanes.
   */
  RBroadcasterRType_EUnitCommandQueueStatus::~RBroadcasterRType_EUnitCommandQueueStatus() = default;

  /**
   * Tears down one listener-status type-info descriptor and releases
   * inherited `scfa::RType` reflection storage lanes.
   */
  RListenerRType_EUnitCommandQueueStatus::~RListenerRType_EUnitCommandQueueStatus() = default;

  [[nodiscard]] RBroadcasterRType_EUnitCommandQueueStatus& BroadcasterStatusRType()
  {
    static RBroadcasterRType_EUnitCommandQueueStatus sType;
    return sType;
  }

  [[nodiscard]] RBroadcasterRType_ECommandEvent& BroadcasterCommandEventRType()
  {
    static RBroadcasterRType_ECommandEvent sType;
    return sType;
  }

  [[nodiscard]] RListenerRType_EUnitCommandQueueStatus& ListenerStatusRType()
  {
    static RListenerRType_EUnitCommandQueueStatus sType;
    return sType;
  }

  [[nodiscard]] RListenerRType_ECommandEvent& ListenerCommandEventRType()
  {
    static RListenerRType_ECommandEvent sType;
    return sType;
  }

  /**
   * Reads listener pointers until a null sentinel and relinks each listener's
   * intrusive broadcaster node before the destination broadcaster sentinel.
   */
  void RBroadcasterRType_ECommandEvent::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    auto* const broadcaster = static_cast<moho::Broadcaster<moho::ECommandEvent>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(broadcaster != nullptr);
    if (!archive || !broadcaster) {
      return;
    }

    moho::Listener<moho::ECommandEvent>* listener = nullptr;
    archive->ReadPointer(&listener, ownerRef);
    while (listener != nullptr) {
      broadcaster->AddListener(listener);
      archive->ReadPointer(&listener, ownerRef);
    }
  }

  /**
   * Serializes one intrusive broadcaster lane by writing each linked command
   * listener pointer as `UNOWNED` and appending a null sentinel pointer.
   */
  void RBroadcasterRType_ECommandEvent::SerSave(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const
  )
  {
    auto* const broadcaster = static_cast<moho::Broadcaster<moho::ECommandEvent>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(broadcaster != nullptr);
    if (!archive || !broadcaster) {
      return;
    }

    const scfa::RRef nullOwner{};

    for (moho::Listener<moho::ECommandEvent>* const listener : broadcaster->mListeners.owners()) {
      archive->WritePointer<moho::Listener<moho::ECommandEvent>>(
        listener, scfa::TrackedPointerState::Unowned, nullOwner
      );
    }

    archive->WritePointer<moho::Listener<moho::ECommandEvent>>(nullptr, scfa::TrackedPointerState::Unowned, nullOwner);
  }

  /**
   * Reads listener pointers until a null sentinel and relinks each `Listener<EUnitCommandQueueStatus>` node before the
   * destination broadcaster sentinel.
   */
  void RBroadcasterRType_EUnitCommandQueueStatus::SerLoad(
    scfa::ReadArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    auto* const broadcaster = static_cast<moho::Broadcaster<moho::EUnitCommandQueueStatus>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(broadcaster != nullptr);
    if (!archive || !broadcaster) {
      return;
    }

    moho::Listener<moho::EUnitCommandQueueStatus>* listener = nullptr;
    archive->ReadPointer(&listener, ownerRef);
    while (listener != nullptr) {
      broadcaster->AddListener(listener);
      archive->ReadPointer(&listener, ownerRef);
    }
  }

  /**
   * Builds `Listener<ECommandEvent>` once from the reflected
   * `ECommandEvent` descriptor's name and returns it.
   */
  const char* RListenerRType_ECommandEvent::GetName() const
  {
    static const fa::string sName = scfa::STR_Printf("Listener<%s>", ResolveECommandEventTypeCachePrimary()->GetName());
    return sName.c_str();
  }
} // namespace

namespace moho
{
  /**
   * Initializes/preregisters reflection type metadata for the
   * `Broadcaster< ECommandEvent >` event-link family.
   */
  scfa::RType* register_Broadcaster_ECommandEvent_RType()
  {
    auto& type = BroadcasterCommandEventRType();
    scfa::PreRegisterRType(typeid(moho::Broadcaster<moho::ECommandEvent>), &type);
    return &type;
  }

  /**
   * Initializes/preregisters reflection type metadata for the
   * `Listener< ECommandEvent >` event-link family.
   */
  scfa::RType* register_Listener_ECommandEvent_RType()
  {
    auto& type = ListenerCommandEventRType();
    scfa::PreRegisterRType(typeid(moho::Listener<moho::ECommandEvent>), &type);
    return &type;
  }

  /**
   * Runs broadcaster command-event type registration.
   */
  void register_Broadcaster_ECommandEvent_RTypeStartup()
  {
    (void)register_Broadcaster_ECommandEvent_RType();
  }

  /**
   * Initializes/preregisters reflection type metadata for the
   * `Broadcaster< EUnitCommandQueueStatus >` event-link family.
   */
  scfa::RType* register_Broadcaster_EUnitCommandQueueStatus_RType()
  {
    auto& type = BroadcasterStatusRType();
    scfa::PreRegisterRType(typeid(moho::Broadcaster<moho::EUnitCommandQueueStatus>), &type);
    return &type;
  }

  /**
   * Initializes/preregisters reflection type metadata for the
   * `Listener< EUnitCommandQueueStatus >` event-link family.
   */
  scfa::RType* register_Listener_EUnitCommandQueueStatus_RType()
  {
    auto& type = ListenerStatusRType();
    scfa::PreRegisterRType(typeid(moho::Listener<moho::EUnitCommandQueueStatus>), &type);
    return &type;
  }

} // namespace moho

namespace scfa
{
  /**
   * Serializes one intrusive `Broadcaster<EUnitCommandQueueStatus>` lane by writing each linked listener pointer as
   * `UNOWNED` and terminating the run with one null pointer record.
   */
  void SaveBroadcasterListenerChainEUnitCommandQueueStatus(
    WriteArchive* const archive,
    void* objectPtr,
    int,
    RRef*
  )
  {
    auto* const broadcaster = static_cast<moho::Broadcaster<moho::EUnitCommandQueueStatus>*>(objectPtr);
    SCFA_ASSERT(archive != nullptr);
    SCFA_ASSERT(broadcaster != nullptr);
    if (!archive || !broadcaster) {
      return;
    }

    const scfa::RRef nullOwner{};

    for (moho::Listener<moho::EUnitCommandQueueStatus>* const listener : broadcaster->mListeners.owners()) {
      archive->WritePointer<moho::Listener<moho::EUnitCommandQueueStatus>>(
        listener, scfa::TrackedPointerState::Unowned, nullOwner
      );
    }

    archive->WritePointer<moho::Listener<moho::EUnitCommandQueueStatus>>(
      nullptr, scfa::TrackedPointerState::Unowned, nullOwner
    );
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_Broadcaster_ECommandEvent_RType_566e21,
  moho::register_Broadcaster_ECommandEvent_RType
)
SCFA_PREREGISTER_INIT(
  register_Listener_ECommandEvent_RType_566e21,
  moho::register_Listener_ECommandEvent_RType
)
SCFA_PREREGISTER_INIT(
  register_Broadcaster_EUnitCommandQueueStatus_RType_566e21,
  moho::register_Broadcaster_EUnitCommandQueueStatus_RType
)
SCFA_PREREGISTER_INIT(
  register_Listener_EUnitCommandQueueStatus_RType_566e21,
  moho::register_Listener_EUnitCommandQueueStatus_RType
)
