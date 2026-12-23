// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/ui/CUIManager.h"
#include "scfa/core/profiling/Profiler.h"

#include <Windows.h>

#include <algorithm>
#include <cstdint>
#include <new>
#include <vector>

#include "scfa/core/utils/Global.h"
#include "scfa/core/utils/Logging.h"
#include "scfa/gal/RenderProfiler.h"
#include "lua/LuaMemAccounting.h"
#include "lua/LuaObject.h"
#include "lua/LuaIncrementalGc.h"
#include "moho/misc/StatItem.h"
#include "moho/misc/Stats.h"
#include "moho/render/d3d/CD3DPrimBatcher.h"
#include "moho/render/font/MsdfTextGpuRenderer.h"
#include "moho/console/TConVarbool.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/app/UserWorkerPool.h"
#include "moho/ui/TouchMouse.h"
#include "moho/ui/UiBusy.h"
#include "moho/ui/UiDisplayScale.h"
#include "moho/ui/UiShapeFallback.h"
#include "moho/ui/UiTransition.h"

namespace moho
{
  bool ui_ParallelMark = true;
  TConVar<bool> gTConVar_ui_ParallelMark(
    "ui_ParallelMark",
    "Mark UI Lua objects on CUserWorkerPool worker threads during garbage collection.",
    &ui_ParallelMark
  );

  bool ui_ParallelSweep = true;
  TConVar<bool> gTConVar_ui_ParallelSweep(
    "ui_ParallelSweep",
    "Sweep UI Lua objects on CUserWorkerPool worker threads during garbage collection.",
    &ui_ParallelSweep
  );

  bool ui_IdleGC = true;
  TConVar<bool>
    gTConVar_ui_IdleGC("ui_IdleGC", "Defer periodic UI Lua GC to the post-present frame idle window.", &ui_IdleGC);

  static bool sPendingUiGc = false;
  static bool sIncrementalCycleDue = false;

  struct UserGcDispatcherRegistrar
  {
    UserGcDispatcherRegistrar()
    {
      RegisterUserGcDispatcher(
        {[](std::size_t count, std::size_t grain, void (*fn)(void*, std::size_t, std::size_t), void* context) {
        CUserWorkerPool::Get().Run(count, grain, fn, context);
      },
         // Off the main thread (the scenario loader's blueprint state) the collection runs
         // serially: it would share the pool and the GC's user-side scratch with the UI's.
         []() {
        return CUserWorkerPool::IsDispatcherThread() ? CUserWorkerPool::ConfiguredWorkerCount() : 0u;
      },
         &ui_ParallelMark,
         &ui_ParallelSweep}
      );
    }
  } gUserGcDispatcherRegistrar;
} // namespace moho

namespace
{

  /**
   * Frames whose owning reference was dropped while a MAUI event was being
   * dispatched. Released by `ReleaseRetiredFrames` on the next UI tick.
   */
  std::vector<std::shared_ptr<moho::CMauiFrame>> gRetiredFrames;

  /**
   * Pacing state for the incremental (5.1-style) Lua collector that the UI VM
   * drives once per frame. `sGcWindowFrames` / `sGcWindowSeconds` measure the
   * real frame rate over the current five-second window; `sGcSecondsPerFrame`
   * keeps the last completed measurement (a conservative 30 FPS default until
   * the first window closes).
   */
  int sGcWindowFrames = 0;
  float sGcWindowSeconds = 0.0f;
  float sGcSecondsPerFrame = 1.0f / 30.0f;

  /** Work budget for one incremental-GC slice, in 5.1 singlestep work units. Units. */
  int ComputeIncrementalGcWorkBudget(
    global_State* const g
  )
  {
    constexpr int kMinWork = 512;
    constexpr int kMaxWork = 65536;
    constexpr double kCycleSeconds = 5.0;
    constexpr double kWorkPerHeapByte = 2.0;

    if (g == nullptr) {
      return kMinWork;
    }

    const lu_mem heapBytes = g->nblocks;
    const lu_mem thresholdBytes = g->GCthreshold;
    const lu_mem thresholdDebt = (heapBytes > thresholdBytes) ? (heapBytes - thresholdBytes) : static_cast<lu_mem>(0);

    // The collector's own debt (bytes allocated past the pause threshold) is
    // only maintained by the allocation-driven path; take the larger of the two
    // so a burst of allocations is paid down faster.
    lu_mem debtBytes = thresholdDebt;
    if (
      const moho::lua_incremental::SState* const incremental = moho::lua_incremental::Find(g);
      incremental != nullptr && incremental->gcdebt > debtBytes
    ) {
      debtBytes = incremental->gcdebt;
    }

    const double effectiveBytes = static_cast<double>(heapBytes) + static_cast<double>(debtBytes);
    const double cycleWork = effectiveBytes * kWorkPerHeapByte;
    const double perFrameWork = cycleWork * (static_cast<double>(sGcSecondsPerFrame) / kCycleSeconds);

    int budget = static_cast<int>(perFrameWork);
    if (budget < kMinWork) {
      budget = kMinWork;
    } else if (budget > kMaxWork) {
      budget = kMaxWork;
    }
    return budget;
  }

  /**
   * Releases one half-open range of `boost::shared_ptr<CMauiFrame>` elements.
   */
  void ReleaseFrameSharedPtrRange(
    std::shared_ptr<moho::CMauiFrame>* begin,
    std::shared_ptr<moho::CMauiFrame>* end
  )
  {
    // Dropping the last owner here runs ~CMauiFrame inline. That is safe on a
    // tick, but not from script: `SetNewLuaState` is reached from Lua - the
    // splash calls EngineStartFrontEndUI from a control's HandleEvent - and the
    // event dispatch that got us there still holds raw pointers into this
    // frame. `CMauiControl::PostEvent` reads a control's parent *before* running
    // the handler and dispatches to it *after*, so freeing the frame here makes
    // that dispatch a virtual call through a released object. ~CMauiFrame would
    // also delete the window-library event mapper whose method is currently on the stack.
    //
    // The engine already defers control deletes for exactly this reason
    // (`Destroy` queues, `PurgeDeleted` frees on the tick); frames are the one
    // owner that escaped it, because they are held by shared_ptr rather than the
    // deleted-control list. Park the owning reference and drop it on the next
    // tick. The frames are already destroyed and unhooked by then - only the
    // `operator delete` moves.
    const bool deferDelete = moho::MAUI_EventDispatchInProgress();
    for (std::shared_ptr<moho::CMauiFrame>* it = begin; it != end; ++it) {
      if (deferDelete && *it) {
        gRetiredFrames.push_back(*it);
      }
      it->reset();
    }
  }

  /**
   * Drops every frame parked by `ReleaseFrameSharedPtrRange`. Called at the top
   * of the UI tick, where no event dispatch is on the stack.
   */
  void ReleaseRetiredFrames()
  {
    // Swap first: ~CMauiFrame runs script (`OnDestroy` on any control still
    // queued) and must not mutate the container being iterated.
    std::vector<std::shared_ptr<moho::CMauiFrame>> retired;
    retired.swap(gRetiredFrames);
  }

  /*
   * Constructs one `boost::shared_ptr<CMauiFrame>` from one raw frame pointer
   * in caller-provided storage.
   *
   * Nothing in the engine builds a frame's shared_ptr this way; the helper had no callers.
   */

  [[nodiscard]] bool IsValidFrameIndex(
    const moho::CUIManager& manager,
    const int frameIdx
  )
  {
    return frameIdx >= 0 && static_cast<std::size_t>(frameIdx) < manager.mFrames.Size();
  }

  /**
   * Republishes the whole engine-statistics tree as the `__EngineStats` global. `STAT_GetLuaTable` is the recursive
   * serializer: it assigns the node's own table, fills in `Name`/`Value` through `StatItem::ToLua`.
   */
  void PublishEngineStatsToLua(
    LuaPlus::LuaState* const state
  )
  {
    if (state == nullptr) {
      return;
    }

    // Built before the globals lookup.
    LuaPlus::LuaObject engineStatsTable{};
    {
      const scfa::gal::CpuProfileScope profileStats("UiStatsBuild"); // FAF instrumentation
      moho::STAT_GetLuaTable(state, moho::GetEngineStats()->mItem.get(), engineStatsTable);
    }

    LuaPlus::LuaObject globals = state->GetGlobals();
    globals.SetObject("__EngineStats", engineStatsTable);
  }

  /*
   * Added in our engine implementation (ui_EngineStatsOnDemand): `__EngineStats` is a fixed, empty proxy table whose
   * `__index` builds the statistics tree the first time a UI frame reads it and answers every read of that frame from
   * the same table. The original rebuilds the tree every frame whether or not any script looks at it, which was about
   * 0.14 ms and 264 of the UI's 302 Lua allocations a frame (issue 455's profile). Every reader in FAF's Lua reads a
   * field (`__EngineStats.Children`), so each still sees a whole tree built this frame; a script that keeps the
   * global in a local (`performance.lua`) now sees live values instead of the table of the frame it ran first.
   */
  bool ui_EngineStatsOnDemand = true;
  moho::TConVar<bool> gTConVar_ui_EngineStatsOnDemand(
    "ui_EngineStatsOnDemand",
    "Build the engine statistics table __EngineStats only when UI script reads it, once a frame at most (1, the "
    "default); 0 rebuilds it every frame as the original does.",
    &ui_EngineStatsOnDemand
  );

  /// Counts UI frames from 1, so a stamp of 0 (a light userdata of null) never matches.
  std::uintptr_t sEngineStatsFrame = 1U;
  /// The UI state whose `__EngineStats` is the proxy; null while the plain table is published.
  LuaPlus::LuaState* sEngineStatsProxyState = nullptr;

  int EngineStatsProxyIndex(
    lua_State* const L
  )
  {
    // 1: the proxy, 2: the key.
    if (lua_getmetatable(L, 1) == 0) {
      return 0;
    }
    const int metatable = lua_gettop(L);
    lua_pushstring(L, "__frame");
    lua_rawget(L, metatable);
    const bool fresh = lua_touserdata(L, -1) == reinterpret_cast<void*>(sEngineStatsFrame);
    lua_pop(L, 1);
    if (!fresh) {
      LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(L);
      LuaPlus::LuaObject engineStatsTable{};
      {
        const scfa::gal::CpuProfileScope profileStats("UiStatsBuild"); // FAF instrumentation
        moho::STAT_GetLuaTable(state, moho::GetEngineStats()->mItem.get(), engineStatsTable);
      }
      lua_pushstring(L, "__cache");
      engineStatsTable.PushStack(state);
      lua_rawset(L, metatable);
      lua_pushstring(L, "__frame");
      lua_pushlightuserdata(L, reinterpret_cast<void*>(sEngineStatsFrame));
      lua_rawset(L, metatable);
    }
    lua_pushstring(L, "__cache");
    lua_rawget(L, metatable);
    lua_pushvalue(L, 2);
    lua_gettable(L, -2);
    return 1;
  }

  void InstallEngineStatsProxy(
    LuaPlus::LuaState* const state
  )
  {
    lua_State* const L = state->m_state;
    const int top = lua_gettop(L);
    lua_pushstring(L, "__EngineStats");
    lua_newtable(L);
    lua_newtable(L);
    lua_pushstring(L, "__index");
    lua_pushcfunction(L, &EngineStatsProxyIndex);
    lua_rawset(L, -3);
    (void)lua_setmetatable(L, -2);
    lua_rawset(L, LUA_GLOBALSINDEX);
    lua_settop(L, top);
  }

  /** Once a UI frame: the proxy when ui_EngineStatsOnDemand is on, else the whole tree as the original does. */
  void UpdateEngineStatsForLua(
    LuaPlus::LuaState* const state
  )
  {
    if (state == nullptr || state->m_state == nullptr) {
      return;
    }
    ++sEngineStatsFrame;
    if (sEngineStatsFrame == 0U) {
      sEngineStatsFrame = 1U;
    }
    if (ui_EngineStatsOnDemand) {
      if (sEngineStatsProxyState != state) {
        InstallEngineStatsProxy(state);
        sEngineStatsProxyState = state;
      }
      return;
    }
    sEngineStatsProxyState = nullptr;
    PublishEngineStatsToLua(state);
  }
} // namespace

/**
 * Initializes inline-storage vectors, cursor-link state, and defaults.
 */
moho::CUIManager::CUIManager()
  : mFrames()
  , mCursor()
  , mLuaState(nullptr)
  , mInputWindows()
  , mHostWindows()
  , mUIControlsAlpha(1.0f)
  , mGCTime(0.0f)
{}

/**
 * Core UI-manager teardown for cursor-link and frame shared-ownership lanes.
 */
void moho::CUIManager::DestroyCore()
{
  mCursor.ResetFromObject(nullptr);

  if (!mFrames.Empty()) {
    ReleaseFrameSharedPtrRange(mFrames.begin(), mFrames.end());
  }

  mFrames.ResetStorageToInline();

  // Teardown is the last safe point; nothing may stay parked past it.
  ReleaseRetiredFrames();
}

/**
 * Full deleting-destructor behavior before object deallocation.
 */
void moho::CUIManager::DeleteDtor()
{
  ClearFrames();
  mHostWindows.ResetStorageToInline();
  mInputWindows.ResetStorageToInline();
  DestroyCore();
}

bool moho::CUIManager::Init()
{
  if (!mFrames.Empty()) {
    scfa::Warnf("CUIManager::Init - called before the UI manager was cleaned up.");
    return false;
  }

  SetFrameLuaState(USER_GetLuaState());
  if (!UI_InitKeyHandler()) {
    scfa::Die("CUIManager::Init - key handler could not be set up.");
  }

  return true;
}

int moho::CUIManager::AddFrame(
  ShellWindow* const inputWindow,
  ShellWindow* const eventHostWindow
)
{
  if (inputWindow == nullptr) {
    return -1;
  }

  mInputWindows.PushBack(inputWindow);
  mHostWindows.PushBack(eventHostWindow);
  const int head = static_cast<int>(mInputWindows.Size() - 1);

  inputWindow->PushEventHandler(new CUIKeyHandler());
  return head;
}

void moho::CUIManager::SetFrameLuaState(
  LuaPlus::LuaState* const state
)
{
  if (mLuaState != state && mLuaState != nullptr && mLuaState->m_state != nullptr) {
    // Only the displayed VM gets idle GC slices. The front end still serves option
    // lookups during a match, so let its next allocation continue the current cycle.
    if (auto* const collector = lua_incremental::Find(mLuaState->m_state->l_G)) {
      collector->frameDriven = false;
    }
  }
  mLuaState = state;
}

bool moho::CUIManager::SetNewLuaState(
  LuaPlus::LuaState* const state
)
{
  UI_ClearInputCapture();
  UI_ClearCurrentDragger();

  if (!mFrames.Empty()) {
    const std::size_t sharedCount = std::min(mFrames.Size(), mInputWindows.Size());
    for (std::size_t index = 0; index < sharedCount; ++index) {
      if (mFrames[index] && mInputWindows[index] != nullptr) {
        (void)mInputWindows[index]->PopEventHandler(false);
      }
    }

    for (std::size_t index = 0; index < mFrames.Size(); ++index) {
      if (mFrames[index]) {
        mFrames[index]->Destroy();
      }
    }

    ReleaseFrameSharedPtrRange(mFrames.begin(), mFrames.end());
    mFrames.ResetStorageToInline();
  }

  // No hover tip shows any more, if the old state could not say so as its controls went: a finger's rest in the new UI
  // would click nothing for it (HeldTip::ReadsTip).
  touch::mouse::TipShown(false, false, 0);

  // The old state's cursor is deleted;
  // the new state's `SetupUI` makes its own. Its weak link clears itself.
  delete GetCursor();
  SetFrameLuaState(state);

  // FAF instrumentation (SCFA_GPU_PROFILE): the profiler counts this state's Lua allocations.
  if (scfa::gal::RenderProfiler::Enabled()) {
    lua::gProfiledAllocations.state =
      mLuaState != nullptr && mLuaState->m_state != nullptr ? mLuaState->m_state->l_G : nullptr;
  }

  if (mLuaState == nullptr) {
    return true;
  }

  // A fresh state only gets the empty placeholder; the tree itself is published
  // per tick from `UpdateFrameRate`. Doing the full serialize here would walk
  // the stat tree before any frame exists.
  LuaPlus::LuaObject globals = mLuaState->GetGlobals();
  (void)globals.CreateTable("__EngineStats", 0, 0);
  // A new state may reuse the old one's address; its placeholder still needs the proxy (ui_EngineStatsOnDemand).
  sEngineStatsProxyState = nullptr;

  for (std::size_t head = 0; head < mInputWindows.Size(); ++head) {
    std::shared_ptr<CMauiFrame> frame = CMauiFrame::Create(mLuaState);
    if (!frame) {
      scfa::Die("CUIManager::Init - root frame could not be created for head %d.", static_cast<int>(head));
    }

    mFrames.PushBack(frame);

    moho::CMauiFrame* const frameView = frame.get();
    frameView->mRenderPass = 8;

    // Sized from the input window, not the host: both GetClientSize calls go
    // through `mInputWindows`.
    const int width = mInputWindows[head]->GetClientSize().x;
    const int height = mInputWindows[head]->GetClientSize().y;

    CScriptLazyVar_float::SetValue(&frameView->mLeftLV, 0.0f);
    CScriptLazyVar_float::SetValue(&frameView->mTopLV, 0.0f);
    CScriptLazyVar_float::SetValue(&frameView->mWidthLV, static_cast<float>(width));
    CScriptLazyVar_float::SetValue(&frameView->mHeightLV, static_cast<float>(height));

    if (frameView->mEventHandler != nullptr) {
      // Pushed, then told which window it is on: wheel events arrive in screen
      // coordinates and are converted to client space through that window.
      mInputWindows[head]->PushEventHandler(frameView->mEventHandler);
      frameView->mEventHandler->mWindow = mInputWindows[head];
    }

    frameView->mTargetHead = static_cast<std::int32_t>(head);
  }

  if (!MAUI_StartMainScript()) {
    scfa::Die("CUIManager::Init - main UI script could not be started.");
  }

  return true;
}

bool moho::CUIManager::HasFrames() const
{
  return !mFrames.Empty();
}

void moho::CUIManager::ClearFrames()
{
  if (!mFrames.Empty()) {
    const std::size_t sharedCount = std::min(mFrames.Size(), mInputWindows.Size());
    for (std::size_t index = 0; index < sharedCount; ++index) {
      if (mFrames[index] && mInputWindows[index] != nullptr) {
        (void)mInputWindows[index]->PopEventHandler(false);
      }
    }

    for (std::size_t index = 0; index < mFrames.Size(); ++index) {
      if (mFrames[index]) {
        mFrames[index]->Destroy();
      }
    }

    ReleaseFrameSharedPtrRange(mFrames.begin(), mFrames.end());
    mFrames.ResetStorageToInline();
  }

  for (std::size_t index = 0; index < mInputWindows.Size(); ++index) {
    ShellWindow* const inputWindow = mInputWindows[index];
    if (inputWindow == nullptr) {
      continue;
    }

    delete inputWindow->PopEventHandler(false);
  }

  mInputWindows.ResetStorageToInline();
  mHostWindows.ResetStorageToInline();
  SetFrameLuaState(nullptr);
}

void moho::CUIManager::UpdateFrameRate(
  const float deltaSeconds
)
{
  SCFA_PROFILE_ZONE_NAMED("UI");
  // FAF instrumentation (SCFA_GPU_PROFILE): the tick's time, and the UI Lua state's
  // allocations and size, for the whole frame and for its OnFrame callbacks apart.
  const scfa::gal::CpuProfileScope profileTick("UiTick");
  ReleaseRetiredFrames();

  {
    SCFA_PROFILE_ZONE_NAMED("UI::FrameWindows");
    const scfa::gal::CpuProfileScope profileOnFrame("UiOnFrame");
    const lua::ProfiledAllocationsSince onFrameAllocations;
    for (std::size_t index = 0; index < mFrames.Size(); ++index) {
      if (mFrames[index]) {
        mFrames[index]->Frame(deltaSeconds);
      }
    }
    // Added in our engine implementation: transitions step here, once for every head (UiTransition.h).
    UI_AdvanceTransitions(deltaSeconds);
    UI_RunShapeFallbacks();
    SCFA_PROFILE_COUNT("ui.lua.allocs.onframe", onFrameAllocations.Blocks());
    SCFA_PROFILE_COUNT("ui.lua.allocbytes.onframe", onFrameAllocations.Bytes());
  }

  if (CMauiCursor* const cursor = GetCursor()) {
    MAUI_UpdateCursor(cursor);
  }

  // Added in our engine implementation (UI scaling and DPI): tells the UI when the window's
  // display scale changed.
  UI_NoteDisplayScale(mLuaState);

  if (mLuaState != nullptr) {
    UpdateEngineStatsForLua(mLuaState);

    mGCTime += deltaSeconds;

    // Measure the real frame rate over the five-second GC window so the
    // incremental slice budget can be spread over the frames that follow.
    sGcWindowFrames += 1;
    sGcWindowSeconds += deltaSeconds;

    if (mGCTime > 5.0f) {
      mGCTime -= 5.0f;
      if (sGcWindowFrames > 0) {
        float secondsPerFrame = sGcWindowSeconds / static_cast<float>(sGcWindowFrames);
        // Keep the measurement sane: a hitch must not shrink the budget for
        // the next window, and a very fast frame must not inflate it.
        if (secondsPerFrame < 1.0f / 240.0f) {
          secondsPerFrame = 1.0f / 240.0f;
        } else if (secondsPerFrame > 1.0f / 10.0f) {
          secondsPerFrame = 1.0f / 10.0f;
        }
        sGcSecondsPerFrame = secondsPerFrame;
      }
      sGcWindowFrames = 0;
      sGcWindowSeconds = 0.0f;
      if (moho::lua_IncrementalGC) {
        // Keep the five-second cadence of the shipped collector, but spread the
        // cycle over frames in UI_ProcessIdleGC instead of stopping the world.
        sIncrementalCycleDue = true;
      } else if (ui_IdleGC) {
        sPendingUiGc = true;
      } else if (mLuaState->m_state != nullptr) {
        const scfa::gal::CpuProfileScope profileGc("UiGc"); // FAF instrumentation
        lua_setgcthreshold(mLuaState->m_state, 0);
      }
    }
  }

  STAT_Frame();
  UI_UpdateCommandFeedbackBlips(deltaSeconds);

  if (scfa::gal::RenderProfiler::Enabled()) {
    // Everything the UI state allocated since the last tick: events, beats and selection changes included.
    static lua::ProfiledAllocationsSince sSinceLastTick;
    SCFA_PROFILE_COUNT("ui.lua.allocs", sSinceLastTick.Blocks());
    SCFA_PROFILE_COUNT("ui.lua.allocbytes", sSinceLastTick.Bytes());
    sSinceLastTick = lua::ProfiledAllocationsSince{};
    if (mLuaState != nullptr && mLuaState->m_state != nullptr) {
      SCFA_PROFILE_COUNT("ui.lua.heapkb", mLuaState->m_state->l_G->nblocks / 1024U);
    }
  }
}

void moho::UI_ProcessIdleGC()
{
  if (moho::lua_IncrementalGC) {
    if (CUIManager* const uiMgr = static_cast<CUIManager*>(UI_GetManager())) {
      if (uiMgr->mLuaState != nullptr && uiMgr->mLuaState->m_state != nullptr) {
        SCFA_PROFILE_ZONE_NAMED("UI::LuaGCStep");
        const scfa::gal::CpuProfileScope profileGc("UiGc"); // FAF instrumentation
        // Work units are 5.1 singlestep costs (bytes of mark traversal), not
        // milliseconds. The budget scales with the current heap size and the
        // allocation debt so that one cycle fits into the five-second window
        // the shipped collector used, while a single frame stays bounded.
        const bool forceStart = sIncrementalCycleDue;
        if (forceStart) {
          // The due request is consumed by this call. Clear it here, when the
          // cycle is started, instead of when it finishes: a flag that stays
          // set for the whole cycle would restart the collector as soon as the
          // cycle reaches Pause again.
          sIncrementalCycleDue = false;
        }
        const int workBudget = ComputeIncrementalGcWorkBudget(uiMgr->mLuaState->m_state->l_G);
        [[maybe_unused]] const bool done = scfa_lua51_gc_slice(uiMgr->mLuaState->m_state, workBudget, forceStart);
      }
    }
    return;
  }

  if (!sPendingUiGc) {
    return;
  }
  sPendingUiGc = false;
  if (CUIManager* const uiMgr = static_cast<CUIManager*>(UI_GetManager())) {
    if (uiMgr->mLuaState != nullptr && uiMgr->mLuaState->m_state != nullptr) {
      const scfa::gal::CpuProfileScope profileGc("UiGc"); // FAF instrumentation
      lua_setgcthreshold(uiMgr->mLuaState->m_state, 0);
    }
  }
}

bool moho::CUIManager::DoBeat()
{
  SCFA_PROFILE_ZONE_NAMED("UI::Beat");
  const scfa::gal::CpuProfileScope profileBeat("UiBeat"); // FAF instrumentation
  UI_FactoryCommandQueueHandlerBeat();
  return UI_LuaBeat();
}

void moho::CUIManager::SetMinimized(
  const bool minimized
)
{
  for (std::size_t index = 0; index < mFrames.Size(); ++index) {
    if (mFrames[index]) {
      mFrames[index]->OnMinimized(minimized);
    }
  }
}

void moho::CUIManager::ClearChildren(
  const int frameIdx
)
{
  if (frameIdx == -1) {
    for (std::size_t index = 0; index < mFrames.Size(); ++index) {
      if (mFrames[index]) {
        mFrames[index]->ClearChildren();
      }
    }
    return;
  }

  if (!IsValidFrameIndex(*this, frameIdx) || !mFrames[static_cast<std::size_t>(frameIdx)]) {
    return;
  }

  mFrames[static_cast<std::size_t>(frameIdx)]->ClearChildren();
}

void moho::CUIManager::OnResize(
  const int frameIdx,
  const int width,
  const int height
)
{
  if (!IsValidFrameIndex(*this, frameIdx)) {
    return;
  }

  std::shared_ptr<CMauiFrame>& frame = mFrames[static_cast<std::size_t>(frameIdx)];
  if (!frame) {
    return;
  }

  frame->SetBounds(width, height);
  MAUI_OnApplicationResize(frameIdx, width, height);
}

void moho::CUIManager::SetUIControlsAlpha(
  const float alpha
)
{
  mUIControlsAlpha = alpha;
}

float moho::CUIManager::GetUIControlsAlpha() const
{
  return mUIControlsAlpha;
}

void moho::CUIManager::SetCursor(
  CMauiCursor* const cursor
)
{
  mCursor.ResetFromObject(cursor);
}

moho::CMauiCursor* moho::CUIManager::GetCursor() const
{
  return mCursor.GetObjectPtr();
}

void moho::CUIManager::ValidateFrame(
  const int frameIdx
)
{
  if (!IsValidFrameIndex(*this, frameIdx)) {
    return;
  }

  std::shared_ptr<CMauiFrame>& frame = mFrames[static_cast<std::size_t>(frameIdx)];
  if (frame) {
    const scfa::gal::CpuProfileScope profileDepth("UiDepth"); // FAF instrumentation
    frame->Render();
  }
}

void moho::CUIManager::RenderFrames(
  const int head,
  CD3DPrimBatcher* const primBatcher
)
{
  // Added in our engine implementation: the vector pieces queued last frame go into the raster cache first.
  MSDF_DrawRasterCache(head);
  primBatcher->SetToViewport(head, *this);

  CD3DDevice* const device = D3D_GetDevice();
  device->SelectFxFile("primbatcher");
  device->SelectTechnique("TAlphaBlendLinearSampleNoDepth");

  primBatcher->mRebuildComposite = 0;

  if (IsValidFrameIndex(*this, head) && mFrames[static_cast<std::size_t>(head)]) {
    mFrames[static_cast<std::size_t>(head)]->RenderChildControls(primBatcher, 1);
  }

  primBatcher->Flush();
}

void moho::CUIManager::DrawUI(
  const int head,
  CD3DPrimBatcher* const primBatcher
)
{
  // Added in our engine implementation: the vector pieces queued last frame go into the raster cache first.
  MSDF_DrawRasterCache(head);
  SCFA_PROFILE_ZONE_NAMED("UI");
  primBatcher->SetToViewport(head, *this);

  CD3DDevice* const device = D3D_GetDevice();
  device->SelectFxFile("primbatcher");
  device->SelectTechnique("TAlphaBlendLinearSampleNoDepth");

  primBatcher->mRebuildComposite = 0;

  if (IsValidFrameIndex(*this, head) && mFrames[static_cast<std::size_t>(head)]) {
    mFrames[static_cast<std::size_t>(head)]->RenderChildControls(primBatcher, 4);
  }

  primBatcher->Flush();
}

void moho::CUIManager::DrawHead(
  const int head,
  CD3DPrimBatcher* const primBatcher
)
{
  // Added in our engine implementation: the vector pieces queued last frame go into the raster cache first.
  MSDF_DrawRasterCache(head);
  primBatcher->SetToViewport(head, *this);

  CD3DDevice* const device = D3D_GetDevice();
  device->SelectFxFile("primbatcher");
  device->SelectTechnique("TAlphaBlendLinearSampleNoDepth");

  primBatcher->mRebuildComposite = 0;

  if (IsValidFrameIndex(*this, head) && mFrames[static_cast<std::size_t>(head)]) {
    mFrames[static_cast<std::size_t>(head)]->RenderChildControls(primBatcher, 8);
  }

  // Added in our engine implementation: the busy spinner over everything while frames run long (UiBusy.h).
  CD3DDevice* const busyDevice = D3D_GetDevice();
  UI_DrawBusyIndicator(
    head,
    *primBatcher,
    static_cast<float>(busyDevice->GetHeadWidth(static_cast<unsigned int>(head))),
    static_cast<float>(busyDevice->GetHeadHeight(static_cast<unsigned int>(head)))
  );

  primBatcher->Flush();
}

void moho::CUIManager::GetControlAtCursor(
  int* const outViewport,
  float* const outX,
  float* const outY,
  CMauiControl** const outControl
)
{
  // The out-parameters are written only on a hit; the callers initialise
  // them (DebugMouseOverControl does).
  const ShellPoint mouse = ShellGetMousePosition();
  for (std::size_t head = 0; head < mInputWindows.Size(); ++head) {
    int x = mouse.x;
    int y = mouse.y;
    mInputWindows[head]->ScreenToClient(&x, &y);

    int width = 0;
    int height = 0;
    mInputWindows[head]->GetClientSize(&width, &height);

    if (ShellRect(ShellPoint(0, 0), ShellSize(width, height)).Inside(x, y)) {
      *outControl = CMauiControl::GetTopmostControl(mFrames[head].get(), static_cast<float>(x), static_cast<float>(y));
      *outX = static_cast<float>(x);
      *outY = static_cast<float>(y);
      *outViewport = static_cast<int>(head);
      return;
    }
  }
}

void moho::CUIManager::DumpControlsUnderMouse()
{
  const ShellPoint mouse = ShellGetMousePosition();
  for (std::size_t head = 0; head < mInputWindows.Size(); ++head) {
    int localX = mouse.x;
    int localY = mouse.y;
    mInputWindows[head]->ScreenToClient(&localX, &localY);

    scfa::Logf("\n\n--- Control dump for head #%d at cursor %d, %d", static_cast<int>(head), localX, localY);

    if (head < mFrames.Size() && mFrames[head]) {
      CMauiFrame::DumpControlsUnder(mFrames[head].get(), static_cast<float>(localX), static_cast<float>(localY));
    }
  }

  scfa::Logf("\n**** Mouse input goes to:");
  UI_DumpCurrentInputCapture();
}

void moho::CUIManager::DebugMouseOverControl(
  CD3DPrimBatcher* const primBatcher
)
{
  int viewport = 0;
  float mouseX = 0.0f;
  float mouseY = 0.0f;
  CMauiControl* control = nullptr;
  GetControlAtCursor(&viewport, &mouseX, &mouseY, &control);

  (void)viewport;
  (void)mouseX;
  (void)mouseY;

  if (control == nullptr) {
    return;
  }

  const std::shared_ptr<CD3DBatchTexture> texture = CD3DBatchTexture::FromSolidColor(0xFFFF00FFu);
  primBatcher->SetTexture(texture);

  const float left = control->Layout(moho::CMauiControl::kLayoutLeft);
  const float right = control->Layout(moho::CMauiControl::kLayoutRight);
  const float top = control->Layout(moho::CMauiControl::kLayoutTop);
  const float bottom = control->Layout(moho::CMauiControl::kLayoutBottom);

  const Vector3f topLeft{left, top, 0.0f};
  const Vector3f widthAxis{right - left, 0.0f, 0.0f};
  const Vector3f heightAxis{0.0f, bottom - top, 0.0f};
  DRAW_Rect(primBatcher, 5.0f, heightAxis, widthAxis, topLeft, 0xFFFF00FFu, nullptr, -1000.0f);
}
