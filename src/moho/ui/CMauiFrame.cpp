// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/ui/UiPrivate.h"
#include "moho/ui/UiTransition.h"
#include "moho/ui/UiShownList.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

#include "lua/LuaMemAccounting.h"
#include "moho/render/d3d/CD3DPrimBatcher.h"
#include "scfa/gal/RenderProfiler.h"

namespace
{
  /*
   * FAF instrumentation (SCFA_GPU_PROFILE), totalled per Lua function prototype and
   * engine control class, so every closure made by one line of script (one per map
   * marker, say) adds to one entry named by its source line, and controls whose engine
   * Frame does the work behind an empty script OnFrame (maui's default) are told apart
   * by class. The 15 costliest are logged with each profile block.
   */
  struct OnFrameSite
  {
    std::string name;
    std::int64_t ticks = 0;
    std::uint64_t calls = 0U;
    std::uint64_t allocBlocks = 0U; // the UI Lua state's allocations during its calls
    std::uint64_t allocBytes = 0U;
  };

  struct OnFrameSiteKey
  {
    const void* function = nullptr;
    const void* controlClass = nullptr;

    bool operator==(const OnFrameSiteKey&) const = default;
  };

  struct OnFrameSiteKeyHash
  {
    std::size_t operator()(
      const OnFrameSiteKey& key
    ) const noexcept
    {
      return std::hash<const void*>{}(key.function) * 31U ^ std::hash<const void*>{}(key.controlClass);
    }
  };

  std::unordered_map<OnFrameSiteKey, OnFrameSite, OnFrameSiteKeyHash>& OnFrameSites()
  {
    static std::unordered_map<OnFrameSiteKey, OnFrameSite, OnFrameSiteKeyHash> sSites;
    return sSites;
  }

  void LogOnFrameSites(
    const double frames
  )
  {
    std::vector<OnFrameSite*> sorted;
    for (auto& entry : OnFrameSites()) {
      if (entry.second.calls != 0U) {
        sorted.push_back(&entry.second);
      }
    }
    std::sort(sorted.begin(), sorted.end(), [](const OnFrameSite* a, const OnFrameSite* b) {
      return a->ticks > b->ticks;
    });
    constexpr std::size_t kLogged = 15U;
    for (std::size_t index = 0; index < sorted.size() && index < kLogged; ++index) {
      const OnFrameSite& site = *sorted[index];
      scfa::Logf(
        "  onframe %-72s %7.2f calls %8.4f ms per frame %7.1f allocs %8.0f bytes",
        site.name.c_str(),
        static_cast<double>(site.calls) / frames,
        scfa::gal::RenderProfiler::TicksToMilliseconds(site.ticks) / frames,
        static_cast<double>(site.allocBlocks) / frames,
        static_cast<double>(site.allocBytes) / frames
      );
    }
    for (OnFrameSite* const site : sorted) {
      site->ticks = 0;
      site->calls = 0U;
      site->allocBlocks = 0U;
      site->allocBytes = 0U;
    }
  }

  /** The key and name of the script function `control` runs as OnFrame. */
  OnFrameSite& FindOnFrameSite(
    moho::CMauiControl* const control
  )
  {
    LuaPlus::LuaObject function{};
    control->FindScript(&function, "OnFrame");
    const std::type_info& controlClass = typeid(*control);
    OnFrameSiteKey key{nullptr, &controlClass};
    if (function.IsFunction()) {
      const auto* const closure = static_cast<const Closure*>(function.m_object.value.p);
      key.function =
        closure->c.isC != 0U ? reinterpret_cast<const void*>(closure->c.f) : static_cast<const void*>(closure->l.p);
    }
    auto& sites = OnFrameSites();
    auto found = sites.find(key);
    if (found != sites.end()) {
      return found->second;
    }
    OnFrameSite site;
    site.name = "<no script OnFrame>";
    if (key.function != nullptr) {
      site.name = "<C function>";
      LuaPlus::LuaState* const state = function.GetActiveState();
      if (state != nullptr && state->m_state != nullptr) {
        function.PushStack(state);
        lua_Debug info{};
        if (lua_getinfo(state->m_state, ">S", &info) != 0 && info.linedefined > 0 && info.source != nullptr) {
          // The path inside the game's archive ("lua\ui\game\unitview.lua"); a loose file (a mod, a hook
          // folder) keeps its last 70 characters, which hold the mod's folder.
          std::string source = info.source[0] == '@' ? info.source + 1 : info.source;
          for (const char* const archive : {".nx2\\", ".nx2/", ".scd\\", ".scd/"}) {
            if (const std::size_t at = source.rfind(archive); at != std::string::npos) {
              source.erase(0, at + std::strlen(archive));
              break;
            }
          }
          if (source.size() > 70U) {
            source = "..." + source.substr(source.size() - 67U);
          }
          site.name = source + ":" + std::to_string(info.linedefined);
        }
      }
    }
    // "class moho::CMauiBitmap" -> " CMauiBitmap"
    std::string className = controlClass.name();
    if (const std::size_t colon = className.rfind(':'); colon != std::string::npos) {
      className.erase(0, colon + 1U);
    } else if (const std::size_t space = className.rfind(' '); space != std::string::npos) {
      className.erase(0, space + 1U);
    }
    site.name += " " + className;
    if (sites.empty()) {
      scfa::gal::RenderProfiler::Get().AddReportHook(&LogOnFrameSites);
    }
    return sites.emplace(key, std::move(site)).first->second;
  }

  void ProfiledControlFrame(
    moho::CMauiControl* const control,
    const float deltaSeconds
  )
  {
    OnFrameSite& site = FindOnFrameSite(control);
    const lua::ProfiledAllocationsSince allocations;
    const std::int64_t start = scfa::gal::RenderProfiler::NowTicks();
    control->Frame(deltaSeconds);
    site.ticks += scfa::gal::RenderProfiler::NowTicks() - start;
    ++site.calls;
    site.allocBlocks += allocations.Blocks();
    site.allocBytes += allocations.Bytes();
  }

  constexpr const char* kCMauiFrameGetTopmostDepthHelpText = "float GetTopmostDepth()";
  constexpr const char* kCMauiFrameGetTargetHeadHelpText = "int GetTargetHead()";
  constexpr const char* kCMauiFrameSetTargetHeadHelpText = "CMauiFrame:SetTargetHead(targetHead)";
  constexpr const char* kInternalCreateFrameHelpText =
    "InternalCreateFrame(luaobj) -- For internal use by CreateFrame()";

  [[nodiscard]] moho::CMauiFrame* ResolveFrameFromLuaObjectOrError(
    const LuaPlus::LuaObject& object,
    LuaPlus::LuaState* state
  )
  {
    constexpr const char* kExpectedGameObjectError = "A game object is required. (Did you use '.' where ':' belongs?)";
    constexpr const char* kDestroyedGameObjectError = "Game object has been discarded";
    constexpr const char* kIncorrectGameObjectTypeError =
      "Wrong type of game object.  (Did you call it using '.' instead of ':'?)";

    moho::CScriptObject** const scriptObjectSlot = moho::SCR_ScriptObjectSlot(object);
    if (!scriptObjectSlot) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kExpectedGameObjectError);
      return nullptr;
    }

    moho::CScriptObject* const scriptObject = *scriptObjectSlot;
    if (!scriptObject) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kDestroyedGameObjectError);
      return nullptr;
    }

    const scfa::RRef sourceRef = moho::SCR_MakeScriptObjectRef(scriptObject);
    const scfa::RRef upcast = scfa::REF_UpcastPtr(sourceRef, scfa::RTypeOf<moho::CMauiFrame>());
    if (!upcast.mObj) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kIncorrectGameObjectTypeError);
      return nullptr;
    }

    return static_cast<moho::CMauiFrame*>(upcast.mObj);
  }

  /**
   * Assigns one retained frame owner into one weak self-owner lane.
   */
  std::weak_ptr<moho::CMauiFrame>* AssignFrameWeakSelfFromSharedOwner(
    const std::shared_ptr<moho::CMauiFrame>& owner,
    std::weak_ptr<moho::CMauiFrame>* const destination
  )
  {
    if (destination == nullptr) {
      return nullptr;
    }

    *destination = owner;
    return destination;
  }
} // namespace

scfa::RType* moho::CMauiFrame::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiFrameGetTopmostDepthL`.
 */
int moho::cfunc_CMauiFrameGetTopmostDepth(
  lua_State* const luaContext
)
{
  return cfunc_CMauiFrameGetTopmostDepthL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiFrame:GetTopmostDepth()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiFrameGetTopmostDepth_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetTopmostDepth",
    &moho::cfunc_CMauiFrameGetTopmostDepth,
    &moho::CScrLuaMetatableFactory<moho::CMauiFrame>::Instance(),
    "CMauiFrame",
    kCMauiFrameGetTopmostDepthHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiFrame` and pushes the topmost depth lane.
 */
int moho::cfunc_CMauiFrameGetTopmostDepthL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiFrameGetTopmostDepthHelpText);

  LuaPlus::LuaObject frameObject(LuaPlus::LuaStackObject(state, 1));
  CMauiFrame* const frame = SCR_FromLua_CMauiFrame(frameObject, state);
  lua_pushnumber(state->m_state, frame->GetTopmostDepth());
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiFrameGetTargetHeadL`.
 */
int moho::cfunc_CMauiFrameGetTargetHead(
  lua_State* const luaContext
)
{
  return cfunc_CMauiFrameGetTargetHeadL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiFrame:GetTargetHead()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiFrameGetTargetHead_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetTargetHead",
    &moho::cfunc_CMauiFrameGetTargetHead,
    &moho::CScrLuaMetatableFactory<moho::CMauiFrame>::Instance(),
    "CMauiFrame",
    kCMauiFrameGetTargetHeadHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiFrame` and pushes integer target-head lane.
 */
int moho::cfunc_CMauiFrameGetTargetHeadL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiFrameGetTargetHeadHelpText);

  LuaPlus::LuaObject frameObject(LuaPlus::LuaStackObject(state, 1));
  CMauiFrame* const frame = SCR_FromLua_CMauiFrame(frameObject, state);
  lua_pushnumber(state->m_state, static_cast<float>(frame->mTargetHead));
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiFrameSetTargetHeadL`.
 */
int moho::cfunc_CMauiFrameSetTargetHead(
  lua_State* const luaContext
)
{
  return cfunc_CMauiFrameSetTargetHeadL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiFrame:SetTargetHead(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiFrameSetTargetHead_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetTargetHead",
    &moho::cfunc_CMauiFrameSetTargetHead,
    &moho::CScrLuaMetatableFactory<moho::CMauiFrame>::Instance(),
    "CMauiFrame",
    kCMauiFrameSetTargetHeadHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiFrame` plus numeric target-head lane and stores it into the
 * frame runtime view.
 */
int moho::cfunc_CMauiFrameSetTargetHeadL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiFrameSetTargetHeadHelpText);

  LuaPlus::LuaObject frameObject(LuaPlus::LuaStackObject(state, 1));
  CMauiFrame* const frame = SCR_FromLua_CMauiFrame(frameObject, state);

  LuaPlus::LuaStackObject targetHeadArg(state, 2);
  if (lua_type(state->m_state, 2) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&targetHeadArg, "number");
  }

  frame->mTargetHead = static_cast<std::int32_t>(lua_tonumber(state->m_state, 2));
  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateFrameL`.
 */
int moho::cfunc_InternalCreateFrame(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateFrameL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateFrame(luaobj)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateFrame_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateFrame",
    &moho::cfunc_InternalCreateFrame,
    nullptr,
    "<global>",
    kInternalCreateFrameHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj)`, constructs one root `CMauiFrame` (no parent), dispatches
 * `DoInit`, and pushes the created control's Lua object.
 */
int moho::cfunc_InternalCreateFrameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kInternalCreateFrameHelpText);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  // constructor in place.
  auto* const frame = AllocateZeroedUiObject<CMauiFrame>(0x134u);
  new (frame) CMauiFrame(&luaObject, nullptr);
  frame->DoInit();
  frame->mLuaObj.PushStack(state);
  return 1;
}

namespace moho
{
  bool ui_CoverCull = true;

  TConVar<bool> gTConVar_ui_CoverCull(
    "ui_CoverCull",
    "Interface: 1 (default) draws nothing under the last control of a pass that paints the whole screen one opaque "
    "colour, as none of it can show; 0 draws every shown control.",
    &ui_CoverCull
  );

  bool ui_CoverMemo = true;

  TConVar<bool> gTConVar_ui_CoverMemo(
    "ui_CoverMemo",
    "Interface: 1 (default) has ui_CoverCull look for a covering bitmap through every shown control only when the "
    "shown list or the frame changed, or every 30 frames, and else check again the one it found; 0 looks every frame. "
    "Covers found later only draw controls nothing shows; no pixel changes.",
    &ui_CoverMemo
  );

  namespace
  {
    constexpr std::uint32_t kCoverRescanFrames = 30u;

    // The last cover search of a pass: the shown list's generation and the frame it ran on, how many frames since,
    // and the index of the cover it found (none: npos). Only the index is kept, so a destroyed control is never read.
    struct CoverMemo
    {
      const void* root = nullptr;
      std::int32_t drawMask = 0;
      std::uint64_t generation = 0;
      scfa::Rect2f frame{};
      std::uint32_t age = 0;
      std::size_t index = static_cast<std::size_t>(-1);
    };

    CoverMemo& FindCoverMemo(
      const void* const root,
      const std::int32_t drawMask
    )
    {
      thread_local std::array<CoverMemo, 8> memos{};
      thread_local std::size_t next = 0uz;
      for (CoverMemo& memo : memos) {
        if (memo.root == root && memo.drawMask == drawMask) {
          return memo;
        }
      }
      CoverMemo& memo = memos[next];
      next = (next + 1uz) % memos.size();
      memo = CoverMemo{};
      memo.root = root;
      memo.drawMask = drawMask;
      return memo;
    }
  } // namespace
} // namespace moho

/**
 * Walks the rendered-child lane and dispatches `DoRender` for each visible
 * child whose render-pass mask intersects the requested draw mask.
 */
void moho::CMauiFrame::RenderChildControls(
  CD3DPrimBatcher* const primBatcher,
  const std::int32_t drawMask
)
{
  if (mInvisible) {
    return;
  }

  // Added in our engine implementation: with transitions running, each control is drawn with its own and its
  // ancestors' effect, and a subtree whose hide transition runs is drawn though hidden (UiTransition.h).
  const bool transitions = UI_TransitionsRunning();
  UiEffectBatch effects(primBatcher);

  struct ClipResetGuard
  {
    CD3DPrimBatcher* batcher = nullptr;
    ~ClipResetGuard()
    {
      if (batcher != nullptr) {
        batcher->ClearClipRect();
      }
    }
  };

  const bool anyClipped = CMauiControl::HasAnyClippedControl() && primBatcher != nullptr;
  ClipResetGuard clipGuard{anyClipped ? primBatcher : nullptr};

  // Cache effective clips by nearest clipping ancestor across this render pass, plus fast parent hit.
  struct ClipAncestorCacheEntry
  {
    const CMauiControl* control = nullptr;
    scfa::Rect2f effectiveClip{};
  };
  std::array<ClipAncestorCacheEntry, 16> clipCache{};
  std::size_t clipCacheCount = 0uz;
  CMauiControl* lastParent = nullptr;
  bool lastParentClipped = false;
  scfa::Rect2f lastParentClip{};

  // Added in our engine implementation: the shown controls kept between frames (UiShownList.h) in place of the whole
  // list, unless a hide transition draws a hidden subtree. Copied into a reused buffer, as drawing may hide a control.
  thread_local std::vector<CMauiControl*> shownCopy;
  thread_local bool shownCopyInUse = false;
  bool useShown = false;
  if (!transitions && !shownCopyInUse) {
    if (const std::vector<CMauiControl*>* const shown = UI_ShownList(this); shown != nullptr) {
      shownCopy.assign(shown->begin(), shown->end());
      useShown = true;
      shownCopyInUse = true;
    }
  }
  struct ShownCopyRelease
  {
    bool held;
    ~ShownCopyRelease()
    {
      if (held) {
        shownCopyInUse = false;
      }
    }
  } const shownCopyRelease{useShown};

  // Added in our engine implementation (ui_CoverCull): what lies under the last control that paints the whole frame
  // one opaque colour in this pass can't show, so it isn't drawn; a world view still is, as its draw sets its camera.
  std::size_t firstShown = 0uz;
  if (ui_CoverCull && useShown) {
    const scfa::Rect2f frame = GetBoundsRect();
    const auto covers = [&](CMauiControl* const control) {
      if (control == nullptr || control->IsHidden() || (drawMask & control->mRenderPass) == 0) {
        return false;
      }
      if (const scfa::RType* const type = control->GetClass(); type != CMauiBitmap::sType) {
        return false;
      }
      bool clipped = false;
      for (const CMauiControl* parent = control->GetParent(); anyClipped && parent != nullptr && !clipped;
           parent = parent->mParent) {
        clipped = parent->mClipChildren;
      }
      return !clipped && static_cast<CMauiBitmap*>(control)->CoversOpaquely(frame.x0, frame.z0, frame.x1, frame.z1);
    };
    // Added in our engine implementation (ui_CoverMemo): the search again only when what it read may have changed;
    // a cover it found is checked every frame, as drawing less than shows would be wrong.
    constexpr std::size_t kNone = static_cast<std::size_t>(-1);
    CoverMemo& memo = FindCoverMemo(this, drawMask);
    const std::uint64_t generation = UI_ShownListGeneration(this);
    bool search = !ui_CoverMemo || memo.generation != generation || ++memo.age >= kCoverRescanFrames ||
      std::memcmp(&memo.frame, &frame, sizeof(frame)) != 0;
    if (!search && memo.index != kNone) {
      if (memo.index < shownCopy.size() && covers(shownCopy[memo.index])) {
        firstShown = memo.index;
      } else {
        search = true;
      }
    }
    if (search) {
      memo.generation = generation;
      memo.frame = frame;
      memo.age = 0u;
      memo.index = kNone;
      for (std::size_t i = shownCopy.size(); i-- > 0uz;) {
        if (covers(shownCopy[i])) {
          firstShown = i;
          memo.index = i;
          break;
        }
      }
    }
  }

  for (std::uint32_t childIndex = 0;; ++childIndex) {
    CMauiControl* const* const renderedBegin = useShown ? shownCopy.data() : mRenderedChildren.begin();
    if (renderedBegin == nullptr) {
      break;
    }

    const std::int32_t renderedCount = useShown ? static_cast<std::int32_t>(shownCopy.size())
                                                : static_cast<std::int32_t>(mRenderedChildren.end() - renderedBegin);
    if (childIndex >= static_cast<std::uint32_t>(renderedCount)) {
      break;
    }

    CMauiControl* const childControl = renderedBegin[childIndex];
    if (childControl == nullptr || (childControl->IsHidden() && !(transitions && childControl->mLeaving))) {
      continue;
    }

    if ((drawMask & childControl->mRenderPass) == 0) {
      continue;
    }

    if (childIndex < firstShown && childControl->GetClass() != CUIWorldView::StaticGetClass()) {
      SCFA_PROFILE_COUNT("ui.covered", 1);
      continue;
    }

    if (transitions && !effects.Use(UI_TransitionEffect(childControl))) {
      continue; // faded out or scaled to nothing
    }

    if (anyClipped) {
      scfa::Rect2f clip{};
      bool clipped = false;
      CMauiControl* const childParent = childControl->GetParent();
      if (childParent != nullptr) {
        if (childParent == lastParent) {
          clipped = lastParentClipped;
          clip = lastParentClip;
        } else {
          CMauiControl* clipper = childParent;
          while (clipper != nullptr && !clipper->mClipChildren) {
            clipper = clipper->mParent;
          }
          if (clipper != nullptr) {
            bool cacheHit = false;
            for (std::size_t i = 0uz; i < clipCacheCount; ++i) {
              if (clipCache[i].control == clipper) {
                clipped = true;
                clip = clipCache[i].effectiveClip;
                cacheHit = true;
                break;
              }
            }
            if (!cacheHit) {
              clip = clipper->GetBoundsRect();
              scfa::Rect2f ancestorClip{};
              if (clipper->ComputeEffectiveClipRect(ancestorClip)) {
                clip.x0 = (std::max)(clip.x0, ancestorClip.x0);
                clip.z0 = (std::max)(clip.z0, ancestorClip.z0);
                clip.x1 = (std::min)(clip.x1, ancestorClip.x1);
                clip.z1 = (std::min)(clip.z1, ancestorClip.z1);
              }
              if (clipCacheCount < clipCache.size()) {
                clipCache[clipCacheCount++] = {clipper, clip};
              }
              clipped = true;
            }
          }
          lastParent = childParent;
          lastParentClipped = clipped;
          lastParentClip = clip;
        }
      }
      if (clipped) {
        if (clip.x1 <= clip.x0 || clip.z1 <= clip.z0) {
          continue;
        }
        primBatcher->SetClipRect(clip);
      } else if (primBatcher->HasClipRect()) {
        primBatcher->ClearClipRect();
      }
    }

    SCFA_PROFILE_COUNT("ui.rendered", 1);
    childControl->DoRender(primBatcher, drawMask);
  }
}

/**
 * Builds one frame control lane, seeds weak-self + deleted-control sentinel fields, creates one frame-owned wx event
 * mapper, and marks this control as requiring one frame update from itself as root owner.
 */
moho::CMauiFrame::CMauiFrame(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "frame")
{

  // Construct the weak self-reference; do not assign to it. This is fresh
  // memory - CMauiControl's ctor does not touch these bytes - so
  // weak_ptr::operator= would call weak_release() on whatever `pi_` happened to
  // hold and write through it.
  new (&mSelfWeak) std::weak_ptr<CMauiFrame>{};

  auto* const deletedListHead = static_cast<CMauiControlListNode*>(&mDeletedControlList);
  mDeletedControlList.mNext = deletedListHead;
  mDeletedControlList.mPrev = deletedListHead;

  mTargetHead = 0;
  mEventHandler = new CMauiEventMapper(this);

  mNeedsFrameUpdate = true;
  mRootFrame = this;
}

/**
 * Purges pending deleted controls, releases one frame-owned wx event mapper, unlinks the deleted-control sentinel, and
 * then tears down base control state.
 */
moho::CMauiFrame::~CMauiFrame()
{
  PurgeDeleted();

  if (mEventHandler != nullptr) {
    delete mEventHandler;
    mEventHandler = nullptr;
  }

  mSelfWeak = std::weak_ptr<CMauiFrame>{};
}

/**
 * Deletes all controls queued in this frame's deleted-control intrusive list
 * and restores the list to empty-sentinel state.
 */
void moho::CMauiFrame::PurgeDeleted()
{
  // Never free while an event is being dispatched: the walk in
  // CMauiControl::PostEvent holds raw parent pointers across the script call
  // that destroyed them. The controls stay on the deleted list and the next
  // tick collects them.
  if (MauiEventDispatchInProgress()) {
    return;
  }

  auto* const deletedListHead = static_cast<CMauiControlListNode*>(&mDeletedControlList);
  while (deletedListHead->mNext != deletedListHead) {
    CMauiControlListNode* const deletedNode = deletedListHead->mPrev;
    deletedNode->ListUnlink();

    if (CMauiControl* const deletedControl = ControlFromParentListNode(deletedNode); deletedControl != nullptr) {
      delete deletedControl;
    }
  }
}

/**
 * Scans descendants and returns maximum control depth lane.
 */
float moho::CMauiFrame::GetTopmostDepth()
{
  float topmostDepth = scfa::nInf;
  for (CMauiControl* controlCursor = DepthFirstSuccessor(this); controlCursor != nullptr;
       controlCursor = controlCursor->DepthFirstSuccessor(this)) {
    const float controlDepth = controlCursor->Layout(moho::CMauiControl::kLayoutDepth);
    if (topmostDepth <= controlDepth) {
      topmostDepth = controlDepth;
    }
  }
  return topmostDepth;
}

/**
 * Logs base control debug state and this frame's event-handler address.
 */
void moho::CMauiFrame::Dump()
{
  CMauiControl::Dump();
  scfa::Logf("Root Frame, head=%p\n", static_cast<const void*>(mEventHandler));
}

/**
 * Resets frame origin to `(0,0)` and stores integer client-size bounds into
 * width/height lazy-var lanes.
 */
void moho::CMauiFrame::SetBounds(
  const int width,
  const int height
)
{
  CScriptLazyVar_float::SetValue(&mLeftLV, 0.0f);
  CScriptLazyVar_float::SetValue(&mTopLV, 0.0f);
  CScriptLazyVar_float::SetValue(&mWidthLV, static_cast<float>(width));
  CScriptLazyVar_float::SetValue(&mHeightLV, static_cast<float>(height));
}

/**
 * Pins this frame as a shared owner by upgrading `mSelfWeak` to a temporary `shared_ptr` so the frame and its subtree
 * survive re-entrant per-control `Frame` callbacks.
 */
void moho::CMauiFrame::Frame(
  const float deltaSeconds
)
{

  // Pin this frame's shared owner for the duration of the tick so descendants
  // cannot tear down the root while they're still iterating.
  std::shared_ptr<CMauiFrame> selfLock(mSelfWeak);

  // FAF instrumentation (SCFA_GPU_PROFILE).
  const bool profiling = scfa::gal::RenderProfiler::Enabled();
  std::uint32_t visited = 0U;
  std::uint32_t invisible = 0U;
  std::uint32_t ticked = 0U;

  CMauiControl* nextControl = DepthFirstSuccessor(this);
  while (nextControl != nullptr) {
    CMauiControl* const currentControl = nextControl;
    nextControl = currentControl->DepthFirstSuccessor(this);

    ++visited;
    if (currentControl->mInvisible) {
      ++invisible;
    }
    if (!currentControl->mInvisible && currentControl->mNeedsFrameUpdate) {
      ++ticked;
      if (profiling) {
        ProfiledControlFrame(currentControl, deltaSeconds);
      } else {
        currentControl->Frame(deltaSeconds);
      }
    }
  }

  SCFA_PROFILE_COUNT("ui.controls", visited);
  SCFA_PROFILE_COUNT("ui.controls.invisible", invisible);
  SCFA_PROFILE_COUNT("ui.onframe.calls", ticked);

  PurgeDeleted();
  // Added in our engine implementation (the Android client): an edit box destroyed with the focus took it
  // without a word to the window, whose keyboard on the screen would stay up.
  MAUI_UpdateTyping(false);
  // selfLock dtor releases the pin here.
}

/**
 * Imports `/lua/maui/frame.lua`, calls `Frame()`, converts the return payload
 * to `CMauiFrame*`, and initializes the frame's weak self-owner lane.
 */
std::shared_ptr<moho::CMauiFrame> moho::CMauiFrame::Create(
  LuaPlus::LuaState* const state
)
{
  std::shared_ptr<CMauiFrame> outFrame{};
  if (state == nullptr || state->m_state == nullptr) {
    return outFrame;
  }

  lua_State* const rawState = state->m_state;
  const int savedTop = lua_gettop(rawState);

  LuaPlus::LuaObject moduleObject = SCR_Import(state, "/lua/maui/frame.lua");
  LuaPlus::LuaObject frameFactory = moduleObject.GetByName("Frame");
  frameFactory.PushStack(state);

  const int callStatus = LuaCallProtected(rawState, 0, 1);
  if (callStatus != 0) {
    const char* errorText = lua_tostring(rawState, -1);
    if (errorText == nullptr) {
      LuaPlus::LuaStackObject errorObject(state, -1);
      errorObject.TypeError("string");
      errorText = "<non-string>";
    }
    scfa::Warnf("Failure inside CMauiFrame::Create(): %s", errorText);
    lua_settop(rawState, savedTop);
    return outFrame;
  }

  LuaPlus::LuaObject frameLuaObject(state, -1);
  CMauiFrame* const frame = ResolveFrameFromLuaObjectOrError(frameLuaObject, state);
  if (frame != nullptr) {
    outFrame = std::shared_ptr<CMauiFrame>(frame);
    (void)AssignFrameWeakSelfFromSharedOwner(outFrame, &frame->mSelfWeak);
  }

  lua_settop(rawState, savedTop);
  return outFrame;
}

/**
 * Walks one frame subtree depth-first, hit-tests each control at `(x, y)`,
 * and calls `Dump()` on every control that matches.
 */
void moho::CMauiFrame::DumpControlsUnder(
  CMauiFrame* const frame,
  const float x,
  const float y
)
{
  for (CMauiControl* control = frame; control != nullptr; control = control->DepthFirstSuccessor(frame)) {
    if (control->HitTest(x, y)) {
      control->Dump();
    }
  }
}

/**
 * Returns the cached reflection descriptor for `CMauiFrame`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CMauiFrame::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiFrame));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiFrame::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
