// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "headless/StateDigest.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "scfa/core/streams/Stream.h"
#include "moho/entity/REntityBlueprint.h"
#include "moho/sim/CSimArmyEconomyInfo.h"
#include "moho/sim/SSTIArmyVariableData.h"
#include "moho/sim/SimDriver.h"
#include "moho/unit/core/Unit.h"

// Added in our engine implementation: see StateDigest.h. Moved from ReplayRunner.cpp unchanged, so the server
// writes the same digests.

namespace scfa::headless
{
  namespace
  {
    /** 64-bit FNV-1a over the fields added, in order. */
    class CStateDigest
    {
    public:
      template <typename T>
      void Add(
        const T& value
      ) noexcept
      {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        Bytes(&value, sizeof(value));
      }

      void Bytes(
        const void* const data,
        const std::size_t size
      ) noexcept
      {
        const auto* const bytes = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i) {
          mHash ^= bytes[i];
          mHash *= 0x100000001B3ull;
        }
      }

      void Text(
        const char* const text
      ) noexcept
      {
        Bytes(text, text != nullptr ? std::strlen(text) + 1u : 0u);
      }

      [[nodiscard]] std::uint64_t Value() const noexcept
      {
        return mHash;
      }

    private:
      std::uint64_t mHash = 0xCBF29CE484222325ull;
    };

    void AddTransform(
      CStateDigest& digest,
      const moho::VTransform& transform
    ) noexcept
    {
      digest.Add(transform.orient_.x);
      digest.Add(transform.orient_.y);
      digest.Add(transform.orient_.z);
      digest.Add(transform.orient_.w);
      digest.Add(transform.pos_.x);
      digest.Add(transform.pos_.y);
      digest.Add(transform.pos_.z);
    }

    // `LuaObject::ToByteStream`'s tags.
    constexpr std::uint8_t kTagNumber = 0;
    constexpr std::uint8_t kTagString = 1;
    constexpr std::uint8_t kTagNil = 2;
    constexpr std::uint8_t kTagBool = 3;
    constexpr std::uint8_t kTagTableBegin = 4;
    constexpr std::uint8_t kTagTableEnd = 5;

    /** As deep as `LuaObject::ToByteStream` writes tables (kScrMaxEncodeDepth), and one more. */
    constexpr unsigned kMaxTableDepth = 1025;

    [[nodiscard]] bool IsHexDigit(
      const char c
    ) noexcept
    {
      return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    }

    [[nodiscard]] bool IsAlphaNumeric(
      const char c
    ) noexcept
    {
      return IsHexDigit(c) || (c >= 'G' && c <= 'Z') || (c >= 'g' && c <= 'z') || c == '_';
    }

    /**
     * The length of an address `%p` printed at `at` (`0x` and hex digits from glibc, 8 or 16 hex digits from the
     * Windows CRT), ending where a word ends; 0 when there is none.
     */
    [[nodiscard]] std::size_t AddressLength(
      const std::string_view text,
      const std::size_t at
    ) noexcept
    {
      std::size_t end = at;
      const bool prefixed = text.size() - at > 2 && text[at] == '0' && (text[at + 1] == 'x' || text[at + 1] == 'X');
      if (prefixed) {
        end += 2;
      }
      const std::size_t digitsFrom = end;
      while (end < text.size() && IsHexDigit(text[end])) {
        ++end;
      }
      const std::size_t digits = end - digitsFrom;
      if (digits == 0 || (!prefixed && digits < 8) || (end < text.size() && IsAlphaNumeric(text[end]))) {
        return 0;
      }
      return end - at;
    }

    /**
     * `text` with every address Lua's `tostring` printed (LuaObjectAuxLib.inl: `table: %p`, `function: %p`,
     * `cfunction: %p`, `thread: %p`, `pointer: %p`, `userdata: <type> at %p = ...`) made `*`.
     */
    [[nodiscard]] std::string WithoutAddresses(
      const std::string_view text
    )
    {
      constexpr std::string_view kBefore[] = {"table: ", "function: ", "thread: ", "pointer: "};
      constexpr std::string_view kUserdata = "userdata: ";
      constexpr std::string_view kUserdataAt = " at ";
      const bool userdata = text.substr(0, kUserdata.size()) == kUserdata;

      std::string out;
      out.reserve(text.size());
      std::size_t i = 0;
      while (i < text.size()) {
        std::size_t before = 0;
        for (const std::string_view prefix : kBefore) {
          if (text.substr(i, prefix.size()) == prefix) {
            before = prefix.size();
            break;
          }
        }
        if (before == 0 && userdata && text.substr(i, kUserdataAt.size()) == kUserdataAt) {
          before = kUserdataAt.size();
        }
        if (before != 0) {
          const std::size_t address = AddressLength(text, i + before);
          if (address != 0) {
            out.append(text.substr(i, before));
            out.push_back('*');
            i += before + address;
            continue;
          }
        }
        out.push_back(text[i]);
        ++i;
      }
      return out;
    }

    /** One `ToByteStream` value at a time, as DigestSyncValue counts it. */
    class CSyncValueWalk
    {
    public:
      explicit CSyncValueWalk(
        const std::span<const std::uint8_t> bytes
      ) noexcept
        : mBytes(bytes)
      {}

      /** The digest of the value at the current position, which moves past it; false if it isn't one. */
      [[nodiscard]] bool Value(
        std::uint64_t& out,
        const unsigned depth
      )
      {
        if (mPos >= mBytes.size()) {
          return false;
        }
        const std::uint8_t tag = mBytes[mPos++];
        CStateDigest digest;
        digest.Add(tag);
        switch (tag) {
        case kTagNumber:
          if (mBytes.size() - mPos < sizeof(float)) {
            return false;
          }
          digest.Bytes(mBytes.data() + mPos, sizeof(float));
          mPos += sizeof(float);
          break;
        case kTagString: {
          const auto* const start = reinterpret_cast<const char*>(mBytes.data() + mPos);
          const void* const end = std::memchr(start, 0, mBytes.size() - mPos);
          if (end == nullptr) {
            return false;
          }
          const std::string_view text(start, static_cast<std::size_t>(static_cast<const char*>(end) - start));
          mPos += text.size() + 1u;
          const std::string folded = WithoutAddresses(text);
          digest.Bytes(folded.data(), folded.size() + 1u);
          break;
        }
        case kTagNil:
          break;
        case kTagBool:
          if (mPos >= mBytes.size()) {
            return false;
          }
          digest.Add(mBytes[mPos++]);
          break;
        case kTagTableBegin: {
          if (depth >= kMaxTableDepth) {
            return false;
          }
          std::vector<std::uint64_t> entries;
          for (;;) {
            if (mPos >= mBytes.size()) {
              return false;
            }
            if (mBytes[mPos] == kTagTableEnd) {
              ++mPos;
              break;
            }
            std::uint64_t key = 0;
            std::uint64_t value = 0;
            if (!Value(key, depth + 1u) || !Value(value, depth + 1u)) {
              return false;
            }
            CStateDigest entry;
            entry.Add(key);
            entry.Add(value);
            entries.push_back(entry.Value());
          }
          std::sort(entries.begin(), entries.end());
          digest.Add(static_cast<std::uint64_t>(entries.size()));
          for (const std::uint64_t entry : entries) {
            digest.Add(entry);
          }
          break;
        }
        default:
          return false;
        }
        out = digest.Value();
        return true;
      }

      [[nodiscard]] std::size_t Position() const noexcept
      {
        return mPos;
      }

    private:
      std::span<const std::uint8_t> mBytes;
      std::size_t mPos = 0;
    };
  } // namespace

  [[nodiscard]] std::uint64_t DigestSyncValue(
    const std::span<const std::uint8_t> bytes
  )
  {
    CStateDigest digest;
    CSyncValueWalk walk(bytes);
    std::uint64_t value = 0;
    if (walk.Value(value, 0u)) {
      digest.Add(value);
      digest.Bytes(bytes.data() + walk.Position(), bytes.size() - walk.Position());
    } else {
      digest.Bytes(bytes.data(), bytes.size());
    }
    return digest.Value();
  }

  [[nodiscard]] std::uint64_t DigestPublishedState(
    const moho::SSyncData& packet
  )
  {
    CStateDigest digest;
    digest.Add(packet.mCurBeat);
    digest.Add(packet.mCurTick);
    for (const moho::SCreateEntityParams& params : packet.mNewEntities) {
      digest.Add(params.mEntityId);
      digest.Text(params.mBlueprint != nullptr ? params.mBlueprint->mBlueprintId.c_str() : nullptr);
    }
    for (const moho::SCreateUnitParams& params : packet.mNewUnits) {
      digest.Add(params.mEntityId);
      digest.Text(params.mBlueprint != nullptr ? params.mBlueprint->mBlueprintId.c_str() : nullptr);
    }
    for (const moho::SEntityVariableUpdateEntry& update : packet.mEntityUpdates) {
      const moho::SSTIEntityVariableData& data = update.mVariableData;
      digest.Add(update.mEntityId);
      digest.Add(data.mScale.x);
      digest.Add(data.mScale.y);
      digest.Add(data.mScale.z);
      digest.Add(data.mHealth);
      digest.Add(data.mMaxHealth);
      digest.Add(data.mIsBeingBuilt);
      digest.Add(data.mIsDead);
      digest.Add(data.mDestroyedByKill);
      AddTransform(digest, data.mCurTransform);
      AddTransform(digest, data.mLastTransform);
      digest.Add(data.mCurImpactValue);
      digest.Add(data.mFractionComplete);
      digest.Add(data.mAttachmentParentRef);
      digest.Add(data.mVisibilityHidden);
      digest.Add(data.mVisibilityMode);
      digest.Add(data.mLayerMask);
    }
    for (const moho::SUnitVariableUpdateEntry& update : packet.mUnitUpdates) {
      const moho::SSTIUnitVariableData& data = update.mVariableData;
      digest.Add(update.mEntityId);
      digest.Add(update.mReconFlags);
      digest.Add(data.mCreator);
      digest.Add(data.mAutoMode);
      digest.Add(data.mIsBusy);
      digest.Add(data.mFuelRatio);
      digest.Add(data.mShieldRatio);
      digest.Add(data.mStunTicks);
      digest.Add(data.mIsPaused);
      digest.Add(data.mJobType);
      digest.Add(data.mFireState);
      digest.Add(data.mWorkProgress);
      digest.Add(data.mTacticalSiloBuildCount);
      digest.Add(data.mNukeSiloBuildCount);
      digest.Add(data.mTacticalSiloStorageCount);
      digest.Add(data.mNukeSiloStorageCount);
      digest.Add(data.mProduced.ENERGY);
      digest.Add(data.mProduced.MASS);
      digest.Add(data.mResourcesSpent.ENERGY);
      digest.Add(data.mResourcesSpent.MASS);
      digest.Add(data.mMaintainenceCost.ENERGY);
      digest.Add(data.mMaintainenceCost.MASS);
      digest.Add(data.mFocusUnit);
      digest.Add(data.mGuardedUnit);
      digest.Add(data.mTargetBlip);
      digest.Add(data.mScriptbits);
      digest.Add(data.mUnitStates);
      for (const moho::CmdId id : data.mCommands) {
        digest.Add(id);
      }
      for (const moho::CmdId id : data.mBuildQueue) {
        digest.Add(id);
      }
    }
    for (const moho::EntId id : packet.mEraseIds) {
      digest.Add(id);
    }
    for (const moho::EntId id : packet.mDeleteIds) {
      digest.Add(id);
    }
    for (const moho::SSTIArmyVariableData& army : packet.mArmyUpdates) {
      const moho::SEconTotals& economy = army.mEconomyTotals;
      for (const auto* pair :
           {&economy.mStored,
            &economy.mIncome,
            &economy.mReclaimed,
            &economy.mLastUseRequested,
            &economy.mLastUseActual}) {
        digest.Add(pair->ENERGY);
        digest.Add(pair->MASS);
      }
      digest.Add(economy.mMaxStorage.ENERGY);
      digest.Add(economy.mMaxStorage.MASS);
    }
    // The Lua `Sync` table, read whole and rewound for the decode that follows.
    if (packet.mStream != nullptr) {
      std::vector<std::uint8_t> bytes;
      char buffer[4096];
      for (;;) {
        const std::size_t read = packet.mStream->Read(buffer, sizeof(buffer));
        if (read == 0) {
          break;
        }
        bytes.insert(bytes.end(), buffer, buffer + read);
      }
      (void)packet.mStream->VirtSeek(scfa::Stream::ModeReceive, scfa::Stream::OriginBegin, 0);
      digest.Add(DigestSyncValue(bytes));
    }
    return digest.Value();
  }
} // namespace scfa::headless
