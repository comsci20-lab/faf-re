// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/audio/AudioReflectionHelpers.h"
#include "moho/audio/CSimSoundManager.h"
#include "moho/audio/ISoundManager.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  using LoopNode = moho::TDatListItem<moho::HSound, void>;

  void SerializeAudioRequestFastVector(scfa::WriteArchive* archive, void* objectPtr, int version, scfa::RRef* ownerRef);

  [[nodiscard]] scfa::RType* CachedAudioRequestVectorType()
  {
    static scfa::RType* type = nullptr;
    if (!type) {
      type = scfa::LookupRType(typeid(scfa::fastvector<moho::SAudioRequest>));
      if (type != nullptr && type->serSaveFunc_ == nullptr) {
        type->serSaveFunc_ = &SerializeAudioRequestFastVector;
      }
    }
    return type;
  }

  /**
   * Serializes one `fastvector<SAudioRequest>` payload by writing count and
   * each request element through reflected write callbacks.
   */
  void SerializeAudioRequestFastVector(
    scfa::WriteArchive* const archive,
    void* const objectPtr,
    const int,
    scfa::RRef* const ownerRef
  )
  {
    if (archive == nullptr) {
      return;
    }

    const auto* const requests = static_cast<const scfa::fastvector<moho::SAudioRequest>*>(objectPtr);

    const unsigned int count = requests != nullptr ? static_cast<unsigned int>(requests->end_ - requests->start_) : 0u;
    archive->WriteUInt(count);
    if (count == 0u || requests == nullptr) {
      return;
    }

    scfa::RType* requestType = moho::SAudioRequest::sType;
    if (requestType == nullptr) {
      requestType = scfa::LookupRType(typeid(moho::SAudioRequest));
      moho::SAudioRequest::sType = requestType;
    }
    SCFA_ASSERT(requestType != nullptr);
    if (requestType == nullptr) {
      return;
    }

    const scfa::RRef owner = ownerRef ? *ownerRef : scfa::RRef{};
    for (unsigned int i = 0; i < count; ++i) {
      archive->Write(
        requestType, const_cast<moho::SAudioRequest*>(requests->start_ + static_cast<std::ptrdiff_t>(i)), owner
      );
    }
  }

  /**
   * Reads unowned `HSound*` lanes until a null terminator and relinks each
   * handle into the `CSimSoundManager` active-loop intrusive list.
   */
  void DeserializeCSimSoundManagerLoopList(
    moho::CSimSoundManager* const manager,
    scfa::ReadArchive* const archive
  )
  {
    if (!manager || !archive) {
      return;
    }

    auto* const listHead = static_cast<LoopNode*>(&manager->mActiveLoops);
    for (;;) {
      moho::HSound* sound = nullptr;
      const scfa::RRef owner{};
      archive->ReadPointer(&sound, &owner);
      if (!sound) {
        break;
      }

      sound->mSimLoopLink.ListLinkAfter(listHead);
    }
  }

  /**
   * Serializes each active loop-handle pointer as one unowned tracked pointer
   * lane, then emits a null pointer terminator.
   */
  void SerializeCSimSoundManagerLoopList(
    const moho::CSimSoundManager* const manager,
    scfa::WriteArchive* const archive
  )
  {
    if (!manager || !archive) {
      return;
    }

    const auto* const listHead = static_cast<const LoopNode*>(&manager->mActiveLoops);
    for (const LoopNode* node = listHead->mNext; node != listHead; node = node->mNext) {
      const moho::HSound* const sound =
        moho::TDatList<moho::HSound, void>::owner_from_member_node<moho::HSound, &moho::HSound::mSimLoopLink>(
          const_cast<LoopNode*>(node)
        );

      archive->WritePointer<moho::HSound>(
        const_cast<moho::HSound*>(sound), scfa::TrackedPointerState::Unowned, scfa::RRef{}
      );
    }

    archive->WritePointer<moho::HSound>(nullptr, scfa::TrackedPointerState::Unowned, scfa::RRef{});
  }

} // namespace

namespace moho
{
  /**
   * Deserializes one `CSimSoundManager` lane by loading `ISoundManager` base
   * state, queued request vector lanes, then active-loop pointer lanes.
   */
  void CSimSoundManager::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->Read(scfa::RTypeOf<moho::ISoundManager>(), static_cast<moho::ISoundManager*>(this), owner);
    archive->Read(CachedAudioRequestVectorType(), &mRequests, owner);
    DeserializeCSimSoundManagerLoopList(this, archive);
  }

  /**
   * Serializes one `CSimSoundManager` lane by writing `ISoundManager` base
   * state, queued request vector lanes, then active-loop pointer lanes.
   */
  void CSimSoundManager::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef owner{};
    archive->Write(
      scfa::RTypeOf<moho::ISoundManager>(),
      const_cast<moho::ISoundManager*>(static_cast<const moho::ISoundManager*>(this)),
      owner
    );
    archive->Write(CachedAudioRequestVectorType(), &mRequests, owner);
    SerializeCSimSoundManagerLoopList(this, archive);
  }
} // namespace moho

namespace moho
{
  struct CSimSoundManagerSerializer : scfa::SerSaveLoadHelper<CSimSoundManager>
  {};
} // namespace moho

namespace
{
  moho::CSimSoundManagerSerializer gCSimSoundManagerSerializer;
} // namespace
