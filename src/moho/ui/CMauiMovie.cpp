// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiPrivate.h"
#include "moho/ui/UiPlacement.h"

namespace
{
  constexpr const char* kInternalCreateMovieHelpText =
    "InternalCreateMovie(luaobj,parent) -- for internal use by CreateMovie()";
  constexpr const char* kCMauiMovieInternalSetHelpText = "bool Movie:InternalSet(filename)";
  constexpr const char* kCMauiMovieLoopHelpText = "Loop(bool)";
  constexpr const char* kCMauiMoviePlayHelpText = "Play()";
  constexpr const char* kCMauiMovieStopHelpText = "Stop()";
  constexpr const char* kCMauiMovieIsLoadedHelpText = "IsLoaded()";
  constexpr const char* kCMauiMovieGetNumFramesHelpText =
    "int GetNumFrames() - returns the number of frames in the movie";
  constexpr const char* kCMauiMovieGetFrameRateHelpText =
    "number GetFrameRate() - returns the frame rate of the movie in FPS";
} // namespace

scfa::RType* moho::CMauiMovie::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateMovieL`.
 */
int moho::cfunc_InternalCreateMovie(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateMovieL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateMovie(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateMovie_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateMovie",
    &moho::cfunc_InternalCreateMovie,
    nullptr,
    "<global>",
    kInternalCreateMovieHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj,parent)`, constructs one `CMauiMovie`, dispatches `OnInit`,
 * and pushes the created control object.
 */
int moho::cfunc_InternalCreateMovieL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kInternalCreateMovieHelpText);

  LuaPlus::LuaObject parentObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const parentControl = SCR_FromLua_CMauiControl(parentObject, state);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  auto* const movie = AllocateZeroedUiObject<CMauiMovie>(0x168u);
  new (movie) CMauiMovie(&luaObject, parentControl);
  movie->DoInit();
  movie->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Constructs one movie control and initializes movie playback/subtitle/lazy-var
 * runtime lanes.
 */
moho::CMauiMovie::CMauiMovie(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "Movie")
  , mMovie(nullptr)
  , mIsPlaying(false)
  , mDoLoop(false)
  , mIsStopped(false)
  , mIsMinimized(false)
  , mSubtitleCache()
  , mMovieWidthLV(luaObject->m_state)
  , mMovieHeightLV(luaObject->m_state)
{
  LuaPlus::LuaObject& controlLuaObject = mLuaObj;
  controlLuaObject.SetObject("MovieWidth", mMovieWidthLV);
  controlLuaObject.SetObject("MovieHeight", mMovieHeightLV);
}

/**
 * Creates a CMovie, swaps it into the control's movie slot (deleting any prior movie), and opens the given file through
 * CMovie::OpenMovie.
 */
bool moho::CMauiMovie::LoadFile(
  const char* const filename
)
{
  if (moho::CFG_GetArgOption("/nomovie", 0u, nullptr)) {
    return false;
  }

  // Allocate + construct a fresh CMovie.
  moho::CMovie* newMovie = nullptr;
  moho::CMovie::AllocateAndConstruct(&newMovie);

  // Swap it into the movie slot, deleting the previous movie (if distinct)
  // through the IMovie virtual deleting destructor.
  moho::CMovie* const previousMovie = mMovie;
  if (newMovie != previousMovie && previousMovie != nullptr) {
    delete previousMovie;
  }
  mMovie = newMovie;

  if (!newMovie->OpenMovie(filename)) {
    scfa::Warnf("Could not open movie %s", filename);
    if (mMovie != nullptr) {
      delete mMovie;
    }
    mMovie = nullptr;
    mIsPlaying = false;
    return false;
  }

  SetDebugName(scfa::STR_Printf("Movie path = %s", filename));
  moho::CScriptLazyVar_float::SetValue(&mMovieWidthLV, static_cast<float>(newMovie->GetWidth()));
  moho::CScriptLazyVar_float::SetValue(&mMovieHeightLV, static_cast<float>(newMovie->GetHeight()));
  return true;
}

/**
 * Tears down one movie control in-place in reverse construction order: destroys `mMovieHeightLV`, destroys
 * `mMovieWidthLV`, releases `mSubtitleCache` string storage.
 */
moho::CMauiMovie::~CMauiMovie()
{
  // `mMovie` is a raw pointer here, so the delete runs from the body, ahead of
  // them.
  if (mMovie != nullptr) {
    delete mMovie;
    mMovie = nullptr;
  }
}

/**
 * Advances movie playback state and dispatches movie script callbacks.
 */
void moho::CMauiMovie::Frame(
  const float deltaSeconds
)
{
  if (mIsMinimized) {
    return;
  }

  CScriptObject* const scriptObject = this;
  if (!mIsPlaying) {
    SetNeedsFrameUpdate(false);
    (void)scriptObject->RunScript("OnFinished");
    return;
  }

  scriptObject->RunScriptNum("OnFrame", deltaSeconds);

  if (mIsStopped) {
    SetNeedsFrameUpdate(false);
    (void)scriptObject->RunScript("OnStopped");
    return;
  }

  moho::CMovie* const moviePlayback = mMovie;
  if (moviePlayback == nullptr) {
    return;
  }

  if (moviePlayback->HasPlaybackFinished()) {
    if (mDoLoop) {
      moviePlayback->StartMoviePlaybackFromName();
    } else {
      mIsPlaying = false;
      SetNeedsFrameUpdate(false);
      (void)scriptObject->RunScript("OnFinished");
    }
    return;
  }

  moviePlayback->UpdatePlaybackFrame();

  const fa::string* const subtitle = moviePlayback->GetSubtitleText();
  if (subtitle != nullptr && mSubtitleCache.view() != subtitle->view()) {
    mSubtitleCache.assign_owned(subtitle->view());
    const char* subtitleText = subtitle->c_str();
    scriptObject->CallbackStr("OnSubtitle", &subtitleText);
  }
}

/**
 * Draws one movie texture quad when playback is active.
 */
void moho::CMauiMovie::DoRender(
  CD3DPrimBatcher* const primBatcher,
  const std::int32_t drawMask
)
{
  (void)drawMask;

  moho::CMovie* const moviePlayback = mMovie;
  if (moviePlayback == nullptr || !mIsPlaying) {
    return;
  }

  const UiReach reach = UI_ReachOfPicture(*this); // behind the whole interface: to the window's edge
  const float left = Layout(kLayoutLeft) - reach.left;
  const float top = Layout(kLayoutTop) - reach.top;
  const float right = Layout(kLayoutRight) + reach.right;
  const float bottom = Layout(kLayoutBottom) + reach.bottom;

  // Slot 14 hands back a retained (px, pi) pair - not the CD3DBatchTexture
  // overload.
  std::shared_ptr<ID3DTextureSheet> movieSheet{};
  moviePlayback->GetTextureSheetHandle(&movieSheet);
  primBatcher->SetTexture(movieSheet);

  const std::uint32_t vertexColor = mVertexAlpha;

  CD3DPrimBatcher::Vertex topLeft{};
  topLeft.mX = left;
  topLeft.mY = top;
  topLeft.mZ = 0.0f;
  topLeft.mColor = vertexColor;
  topLeft.mU = 0.0f;
  topLeft.mV = 0.0f;

  CD3DPrimBatcher::Vertex topRight{};
  topRight.mX = right;
  topRight.mY = top;
  topRight.mZ = 0.0f;
  topRight.mColor = vertexColor;
  topRight.mU = 1.0f;
  topRight.mV = 0.0f;

  CD3DPrimBatcher::Vertex bottomRight{};
  bottomRight.mX = right;
  bottomRight.mY = bottom;
  bottomRight.mZ = 0.0f;
  bottomRight.mColor = vertexColor;
  bottomRight.mU = 1.0f;
  bottomRight.mV = 1.0f;

  CD3DPrimBatcher::Vertex bottomLeft{};
  bottomLeft.mX = left;
  bottomLeft.mY = bottom;
  bottomLeft.mZ = 0.0f;
  bottomLeft.mColor = vertexColor;
  bottomLeft.mU = 0.0f;
  bottomLeft.mV = 1.0f;

  primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
}

/**
 * Stops active movie playback while minimized and resumes playback when the
 * control is restored from minimized state.
 */
void moho::CMauiMovie::OnMinimized(
  const bool minimized
)
{

  if (minimized) {
    if (mIsPlaying && !mIsStopped) {
      moho::CMovie* const moviePlayback = mMovie;
      if (moviePlayback != nullptr) {
        moviePlayback->Stop();
        mIsMinimized = true;
        CMauiControl::OnMinimized(minimized);
        return;
      }
    }
  } else if (mIsMinimized) {
    // Changed in our engine implementation: a script may have set a film that didn't open meanwhile.
    if (mMovie != nullptr) {
      mMovie->PlayMovie();
    }
    mIsMinimized = false;
  }

  CMauiControl::OnMinimized(minimized);
}

/**
 * Updates the movie loop flag lane used by playback runtime.
 */
void moho::CMauiMovie::Loop(
  const bool shouldLoop
)
{
  mDoLoop = shouldLoop;
}

/**
 * Starts attached movie playback and updates control frame-update lanes.
 */
void moho::CMauiMovie::Play()
{
  moho::CMovie* const moviePlayback = mMovie;

  mIsPlaying = false;
  SetNeedsFrameUpdate(true);
  if (moviePlayback != nullptr) {
    moviePlayback->PlayMovie();
    mIsPlaying = true;
    mIsStopped = false;
  }
}

/**
 * Stops attached movie playback and records stopped state.
 */
void moho::CMauiMovie::Stop()
{
  moho::CMovie* const moviePlayback = mMovie;
  if (moviePlayback != nullptr) {
    mIsStopped = true;
    moviePlayback->Stop();
  }
}

/**
 * Returns whether the attached movie resource exists and is loaded.
 */
bool moho::CMauiMovie::IsLoaded() const
{
  return mMovie != nullptr && mMovie->IsLoaded();
}

/**
 * Returns frame count from attached movie playback resource. Changed in our engine implementation: a control whose film
 * didn't open (a missing file, /nomovie) has none, where the original read through a null pointer.
 */
std::int32_t moho::CMauiMovie::GetNumFrames() const
{
  return mMovie != nullptr ? mMovie->GetFrameCount() : 0;
}

/**
 * Returns playback framerate from attached movie resource. Without a film (GetNumFrames) it is 1, so that the length
 * FAF's movie.lua works out from the two is 0 s and not 0 / 0.
 */
float moho::CMauiMovie::GetFrameRate() const
{
  return mMovie != nullptr ? mMovie->GetFrameRate() : 1.0f;
}

/**
 * Logs this movie control label and current `mIsPlaying` state.
 */
void moho::CMauiMovie::Dump()
{
  CMauiControl::Dump();
  scfa::Logf("CMauiMovie");

  const char* const isPlaying = mIsPlaying ? "true" : "false";
  scfa::Logf("Movie playing: %s", isPlaying);
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiMovieInternalSetL`.
 */
int moho::cfunc_CMauiMovieInternalSet(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieInternalSetL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:InternalSet(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieInternalSet_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalSet",
    &moho::cfunc_CMauiMovieInternalSet,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieInternalSetHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` plus filename string, calls `LoadFile`, and returns
 * one boolean success lane.
 */
int moho::cfunc_CMauiMovieInternalSetL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiMovieInternalSetHelpText);

  LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);

  LuaPlus::LuaStackObject filenameArg(state, 2);
  const char* filename = lua_tostring(state->m_state, 2);
  if (filename == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&filenameArg, "string");
    filename = "";
  }

  const bool loaded = movie->LoadFile(filename);
  lua_pushboolean(state->m_state, loaded);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_CMauiMovieLoopL`.
 */
int moho::cfunc_CMauiMovieLoop(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieLoopL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:Loop(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieLoop_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "Loop",
    &moho::cfunc_CMauiMovieLoop,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieLoopHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` plus bool and updates loop state.
 */
int moho::cfunc_CMauiMovieLoopL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiMovieLoopHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);

  LuaPlus::LuaStackObject loopArg(state, 2);
  movie->Loop(loopArg.GetBoolean());

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_CMauiMoviePlayL`.
 */
int moho::cfunc_CMauiMoviePlay(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMoviePlayL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:Play()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMoviePlay_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "Play",
    &moho::cfunc_CMauiMoviePlay,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMoviePlayHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` and starts playback.
 */
int moho::cfunc_CMauiMoviePlayL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiMoviePlayHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);
  movie->Play();

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_CMauiMovieStopL`.
 */
int moho::cfunc_CMauiMovieStop(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieStopL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:Stop()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieStop_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "Stop",
    &moho::cfunc_CMauiMovieStop,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieStopHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` and stops playback.
 */
int moho::cfunc_CMauiMovieStopL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiMovieStopHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);
  movie->Stop();

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_CMauiMovieIsLoadedL`.
 */
int moho::cfunc_CMauiMovieIsLoaded(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieIsLoadedL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:IsLoaded()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieIsLoaded_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "IsLoaded",
    &moho::cfunc_CMauiMovieIsLoaded,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieIsLoadedHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` and returns whether it has loaded movie content.
 */
int moho::cfunc_CMauiMovieIsLoadedL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiMovieIsLoadedHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  const CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);
  lua_pushboolean(state->m_state, movie->IsLoaded());
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiMovieGetNumFramesL`.
 */
int moho::cfunc_CMauiMovieGetNumFrames(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieGetNumFramesL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:GetNumFrames()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieGetNumFrames_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetNumFrames",
    &moho::cfunc_CMauiMovieGetNumFrames,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieGetNumFramesHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` and returns frame-count numeric result.
 */
int moho::cfunc_CMauiMovieGetNumFramesL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiMovieGetNumFramesHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  const CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);
  lua_pushnumber(state->m_state, static_cast<float>(movie->GetNumFrames()));
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiMovieGetFrameRateL`.
 */
int moho::cfunc_CMauiMovieGetFrameRate(
  lua_State* const luaContext
)
{
  return cfunc_CMauiMovieGetFrameRateL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiMovie:GetFrameRate()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiMovieGetFrameRate_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetFrameRate",
    &moho::cfunc_CMauiMovieGetFrameRate,
    &moho::CScrLuaMetatableFactory<moho::CMauiMovie>::Instance(),
    "CMauiMovie",
    kCMauiMovieGetFrameRateHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiMovie` and returns frame-rate numeric result.
 */
int moho::cfunc_CMauiMovieGetFrameRateL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMauiMovieGetFrameRateHelpText);

  const LuaPlus::LuaObject movieObject(LuaPlus::LuaStackObject(state, 1));
  const CMauiMovie* const movie = SCR_FromLua_CMauiMovie(movieObject, state);
  lua_pushnumber(state->m_state, movie->GetFrameRate());
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Returns the cached reflection descriptor for `CMauiMovie`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CMauiMovie::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiMovie));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiMovie::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
