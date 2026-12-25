// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CSimSoundManager.h"

#include <algorithm>
#include <cstddef>

#include "moho/entity/Entity.h"
#include "moho/sim/Sim.h"
#include "scfa/core/containers/ArchiveSerialization.h"

namespace
{
  using LoopNode = moho::TDatListItem<moho::HSound, void>;
  using LoopList = moho::TDatList<moho::HSound, void>;

  moho::HSound* LoopOwnerFromNode(
    LoopNode* node
  )
  {
    return LoopList::owner_from_member_node<moho::HSound, &moho::HSound::mSimLoopLink>(node);
  }

  /**
   * Appends one `SAudioRequest` into the owner request queue. Expressed here as a direct `fastvector::PushBack` call
   * which inlines to the same control flow at `sizeof(SAudioRequest)=0x1C` stride.
   */
  void QueueRequest(
    moho::CSimSoundManager& manager,
    const moho::SAudioRequest& request
  )
  {
    manager.mRequests.PushBack(request);
  }

  /**
   * Assigns one `fastvector_n<SAudioRequest, 64>` into another while reusing
   * destination storage when capacity is sufficient.
   */
  [[nodiscard]] scfa::fastvector_n<moho::SAudioRequest, 8>* CopyRequests(
    scfa::fastvector_n<moho::SAudioRequest, 8>& destination,
    const scfa::fastvector_n<moho::SAudioRequest, 64>& source
  )
  {
    // Source and destination carry different inline capacities, so the
    // identity guard compares addresses rather than references.
    if (static_cast<const void*>(&destination) == static_cast<const void*>(&source)) {
      return &destination;
    }

    const std::size_t destinationCount = destination.Size();
    const std::size_t sourceCount = source.Size();

    if (destinationCount >= sourceCount) {
      if (sourceCount != 0u) {
        std::copy_n(source.start_, sourceCount, destination.start_);
      }
      destination.SetSizeUnchecked(sourceCount);
      return &destination;
    }

    if (destination.Capacity() < sourceCount) {
      destination.Grow(sourceCount);
    }

    if (destinationCount != 0u) {
      std::copy_n(source.start_, destinationCount, destination.start_);
    }
    if (sourceCount > destinationCount) {
      std::copy(
        source.start_ + static_cast<std::ptrdiff_t>(destinationCount),
        source.start_ + static_cast<std::ptrdiff_t>(sourceCount),
        destination.start_ + static_cast<std::ptrdiff_t>(destinationCount)
      );
    }

    destination.SetSizeUnchecked(sourceCount);
    return &destination;
  }

} // namespace

namespace moho
{
  /**
   * Initializes one `CSimSoundManager` runtime object with owner-sim pointer,
   * inline request-vector lanes, and self-linked active-loop sentinel.
   */
  CSimSoundManager::CSimSoundManager(
    Sim* const ownerSim
  )
    : mOwnerSim(ownerSim)
    , mRequests()
    , mActiveLoops()
  {
    mRequests.ResetStorageToInline();
    mActiveLoops.ListUnlink();
  }

  /**
   * Queues opcode-0 (one-shot) request with entity position/current layer.
   */
  void CSimSoundManager::AddEntitySound(
    Entity* entity,
    CSndParams* params
  )
  {
    SAudioRequest request{};
    request.position = entity->mVarDat.mCurTransform.pos_;
    request.layer = entity->mVarDat.mLayerMask;
    request.params = params;
    request.sound = nullptr;
    request.requestType = EAudioRequestType::EntitySound;
    QueueRequest(*this, request);
  }

  /**
   * Copies pending requests into caller-owned vector and resets local queue to inline storage. `Sim::Sync` hands in the
   * sync packet's eight-slot lane.
   */
  void CSimSoundManager::DrainRequests(
    scfa::fastvector_n<SAudioRequest, 8>& outRequests
  )
  {
    (void)CopyRequests(outRequests, mRequests);
    mRequests.ResetStorageToInline();
  }

  /**
   * Queues opcode-1 loop-start request and links handle at list tail.
   */
  TDatListItem<HSound, void>* CSimSoundManager::AddLoop(
    HSound* sound
  )
  {
    SAudioRequest request{};
    request.position = moho::math::Vector3f{};
    request.layer = LAYER_None;
    request.params = nullptr;
    request.sound = sound;
    request.requestType = EAudioRequestType::StartLoop;
    QueueRequest(*this, request);

    auto* const loopNode = &sound->mSimLoopLink;
    loopNode->ListLinkBefore(static_cast<LoopNode*>(&mActiveLoops));
    return loopNode;
  }

  /**
   * If the handle is active, queues opcode-2 stop-loop request and unlinks it.
   */
  TDatListItem<HSound, void>* CSimSoundManager::StopLoop(
    HSound* sound
  )
  {
    auto* const sentinel = static_cast<LoopNode*>(&mActiveLoops);
    auto* node = mActiveLoops.mNext;
    while (node != sentinel) {
      if (LoopOwnerFromNode(node) == sound) {
        break;
      }
      node = node->mNext;
    }

    if (node == sentinel) {
      return node;
    }

    SAudioRequest request{};
    request.position = moho::math::Vector3f{};
    request.layer = LAYER_None;
    request.params = nullptr;
    request.sound = sound;
    request.requestType = EAudioRequestType::StopLoop;
    QueueRequest(*this, request);

    sound->mSimLoopLink.ListUnlink();
    return &sound->mSimLoopLink;
  }

  /**
   * void
   *
   * Drains active loop list by repeatedly dispatching slot-3 stop requests.
   */
  void CSimSoundManager::Shutdown()
  {
    auto* const sentinel = static_cast<LoopNode*>(&mActiveLoops);
    ISoundManager* const soundManager = this;
    while (mActiveLoops.mNext != sentinel) {
      HSound* const sound = LoopOwnerFromNode(mActiveLoops.mNext);
      soundManager->StopLoop(sound);
    }
  }

  /**
   * Unlinks the loop ring so no `HSound` is left naming the sentinel this object is about to take with it. That unlink
   * is `mActiveLoops`' own destructor -- see the note on the declaration.
   */
  CSimSoundManager::~CSimSoundManager() = default;
} // namespace moho

namespace moho
{
  void CSimSoundManager::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    Sim* sim = nullptr;
    const scfa::RRef owner{};
    archive.ReadPointer(&sim, &owner);
    result.SetUnowned(scfa::MakeRRef(static_cast<ISoundManager*>(new CSimSoundManager(sim))), 0u);
  }

  void CSimSoundManager::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    archive.WritePointer(mOwnerSim, scfa::TrackedPointerState::Unowned, scfa::RRef{});
    result.SetUnowned(0u);
  }

  struct CSimSoundManagerConstruct : scfa::SerConstructHelper<CSimSoundManager>
  {};

  struct CSimSoundManagerSaveConstruct : scfa::SerSaveConstructHelper<CSimSoundManager>
  {};
} // namespace moho

namespace
{
  moho::CSimSoundManagerConstruct gCSimSoundManagerConstruct;

  moho::CSimSoundManagerSaveConstruct gCSimSoundManagerSaveConstruct;
} // namespace
