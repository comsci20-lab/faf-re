// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <exception>

#include <memory>
#include "scfa/core/utils/Sync.h"
#include "legacy/containers/String.h"
#include "moho/containers/TDatList.h"
#include "legacy/thread/Thread.h"

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class CWldMap;
  struct CBackgroundTaskControl;
  class IClientManager;
  class LaunchInfoBase;
  class RRuleGameRules;
  struct SWldScenarioInfo;

  /**
   * Address evidence:
   * - ctor use (CWldSession::CWldSession)
   *
   * Session bootstrap payload passed into world-session creation.
   */
  struct SWldSessionInfo
  {
    fa::string mMapName;
    std::shared_ptr<LaunchInfoBase> mLaunchInfo;
    bool mIsBeingRecorded;
    bool mIsReplay;
    bool mIsMultiplayer;
    IClientManager* mClientManager;
    std::uint32_t mSourceId;

    /**
     * Releases owned client-manager bootstrap object, then tears down launch
     * info and map-name lanes via normal member destruction.
     */
    ~SWldSessionInfo();
  };

  /** Added in our engine implementation: the game about to load, until its interface is built; null when none is. */
  [[nodiscard]] const SWldSessionInfo* WLD_GetPendingSessionInfo();

  /**
   * Address evidence:
   * - extracted by CWldSessionLoaderImpl path
   *
   * Transient loaded game objects transferred into CWldSession creation.
   */
  struct SWldGameData
  {
    LuaPlus::LuaState* mState;
    RRuleGameRules* mGameRules;
    CWldMap* mWldMap;
  };

  /**
   * Releases the three owned handles carried by one transient `SWldGameData` holder in the exact binary order (map,
   * rules, lua state) so that `LoadGameData`'s SEH unwinder and `func_DoLoading`'s post-use cleanup see identical.
   */
  void ReleaseWldGameDataHandles(SWldGameData* gameData);

  enum class EWldScenarioLoadControlState : std::uint32_t
  {
    kNotStarted = 0,
    kPaused = 1,
    kRunning = 2,
    kReadyForDestroy = 3,
    kCompleted = 4,
  };

  class XBackgroundTaskAborted : public std::exception
  {
  public:
    XBackgroundTaskAborted() noexcept = default;

    /**
     * Copy-constructs background-task-aborted exception state.
     */
    XBackgroundTaskAborted(const XBackgroundTaskAborted& other) noexcept;

    /**
     * Destroys background-task-aborted exception instance.
     */
    ~XBackgroundTaskAborted() noexcept override;
  };

  // The worker hands the entry point a control whose `mHandle` is the load
  // control driving it, so progress reported from deep inside a load finds its
  // way back.
  using WldScenarioLoadEntryFn = void (*)(SWldScenarioInfo*, CBackgroundTaskControl*);

  /**
   * Address evidence:
   *
   * Legacy wake/signal primitive block embedded inside scenario load control.
   */
  struct SWldScenarioLoadWakeSet
  {
    void* mWakeEvent;
    void* mQueueSemaphore;
    void* mCountersMutex;
    std::uint32_t mGoneCount;
    std::uint32_t mBlockedCount;
    std::uint32_t mWaitingCount;

    SWldScenarioLoadWakeSet();
    ~SWldScenarioLoadWakeSet();

    void SignalOne() const;
    void WaitOne() const;
  };

  /**
   * Address evidence:
   * - callback object placement
   * - bind helper.
   *
   * Stores loader worker entry callback and bound scenario owner.
   */
  struct SWldScenarioLoadCallbackStorage
  {
    void* mDispatchOwner;
    WldScenarioLoadEntryFn mEntryPoint;
    SWldScenarioInfo* mScenario;

    void Bind(WldScenarioLoadEntryFn entryPoint, SWldScenarioInfo* scenario);
    void Invoke(CBackgroundTaskControl* loadControl) const;
  };

  struct SWldScenarioLoadTask;

  /**
   * Address evidence:
   * - ctor alloc/construct (alloc size 0x70).
   *
   * Per-scenario async load control object: thread state, stop/pause flags,
   * wake primitives, and bound worker callback payload.
   */
  struct SWldScenarioLoadControl
  {
    scfa::core::Mutex mMutex;
    fa::string mThreadName;
    SWldScenarioLoadCallbackStorage mCallback;
    EWldScenarioLoadControlState mState;
    std::uint32_t mProgressToken;
    bool mPauseRequested;
    bool mStopRequested;
    SWldScenarioLoadWakeSet mWakeSet;
    bool mDisposeAfterWorkerExit;

    SWldScenarioLoadControl(const char* workerName, SWldScenarioInfo* owner, WldScenarioLoadEntryFn entryPoint);

    ~SWldScenarioLoadControl();

    /// Added in our engine implementation: `mState` as the worker last left it. Takes `mMutex`, so not from under it.
    [[nodiscard]] EWldScenarioLoadControlState State();

    void RequestPause();

    void RequestStop();

    void StartOrResume(SWldScenarioLoadTask& ownerTask);

    void RunWorkerThread();

    /**
     * Updates loader progress state, waits while pause is requested, and throws
     * `XBackgroundTaskAborted` when stop is requested.
     */
    void UpdateLoadingProgress();
  };

  /**
   * Address evidence:
   *
   * Runtime async-load task pair attached to SWldScenarioInfo.
   */
  struct SWldScenarioLoadTask
  {
    SWldScenarioLoadControl* mControl;
    fa::thread* mWorkerThread;

    static SWldScenarioLoadTask*
    Create(const char* workerName, SWldScenarioInfo* owner, WldScenarioLoadEntryFn entryPoint);

    static void AssignWithRelease(SWldScenarioLoadTask*& slot, SWldScenarioLoadTask* replacement);

    void ReleaseOwnedResources();
  };

  /**
   * Address evidence:
   * - ctor (alloc size 0x54)
   * - cleanup path
   *
   * Per-scenario loader entry tracked by CWldSessionLoaderImpl intrusive list.
   */
  struct SWldScenarioInfo : TDatListItem<SWldScenarioInfo, void>
  {
    fa::string mMapName;
    fa::string mGameMods;
    union
    {
      bool mUnloadRequested;
      bool mRequested; // compat alias
    };
    bool mLoaded;
    std::uint16_t mLoadFlags{};
    SWldScenarioLoadTask* mLoadTask;
    CWldMap* mWldMap;
    LuaPlus::LuaState* mState;
    RRuleGameRules* mGameRules;

    /**
     * Initializes list links, lower-cases map name, copies game-mods, and clears runtime owners.
     */
    SWldScenarioInfo(const char* mapName, const fa::string& gameMods);

    /**
     * Releases owned runtime objects (rules/lua/map/load-task) and unlinks this node.
     */
    void ResetAndUnlink();
  };

  using SGameData = SWldGameData;
  using SScenarioInfo = SWldScenarioInfo;
} // namespace moho
