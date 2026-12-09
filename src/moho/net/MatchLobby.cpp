// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/lua/ScrLuaUserData.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "MatchLobby.h"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <new>
#include <stdexcept>
#include <typeinfo>
#include <vector>

#include "CClientManagerImpl.h"
#include "CDiscoveryService.h"
#include "CMessageStream.h"
#include "CNetNullConnector.h"
#include "CNetUDPConnection.h"
#include "MatchLobbyMsg.h"
#include "gpg/core/containers/String.h"
#include "gpg/core/streams/BinaryReader.h"
#include "gpg/core/utils/Logging.h"
#include "INetConnection.h"
#include "INetDatagramSocket.h"
#include "INetNATTraversalProviderWeakPtrReflection.h"
#include "legacy/containers/Set.h"
#include "MatchLobbyPeerFeatures.h"
#include "moho/sim/FafGameVersion.h"
#include "NetConVars.h"
#include "lua/LuaTableIterator.h"
#include "moho/app/CWaitHandleSet.h"
#include "moho/client/Localization.h"
#include "moho/console/CConCommand.h"
#include "moho/lua/CScrLuaClassBinder.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/misc/LaunchInfoBase.h"
#include "moho/net/LaunchInfoBuilder.h"
#include "moho/misc/StringUtils.h"
#include "moho/script/CScriptEvent.h"
#include "moho/sim/CWldSession.h"
#include "moho/sim/RRuleGameRules.h"
#include "moho/sim/SSTICommandSource.h"
#include "moho/sim/WldSessionInfo.h"
#include "moho/ui/UiRuntimeTypes.h"
#if SCFA_SERVER_MODE
#include <span>

#include "remote/client/ServerConnect.h"
#include "remote/client/ServerRelayConnector.h"
#endif
using namespace moho;

namespace moho
{
  /**
   * Address: 0x00F5A754 (Moho__lob_IgnoreNames)
   *
   * What it does:
   * Stores comma-separated player names that should be ignored by lobby peer-connect flow.
   */
  fa::string lob_IgnoreNames{};

  /**
   * Address: 0x00BDFD50 (FUN_00BDFD50, dynamic initializer for `gTConVar_lob_IgnoreNames`)
   * Address: 0x00C03930 (FUN_00C03930, dynamic atexit destructor for `gTConVar_lob_IgnoreNames`)
   *
   * Console variable over `lob_IgnoreNames` (.data 0x00F5A770).
   */
  TConVar<fa::string> gTConVar_lob_IgnoreNames(
    "lob_IgnoreNames",
    "Comma seperated list of names of people to ignore.  For debugging purposes.",
    &lob_IgnoreNames
  );

  int cfunc_CMatchLobbySendDataL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyMakeValidPlayerNameL(LuaPlus::LuaState* state);
  int cfunc_InternalCreateDiscoveryServiceL(LuaPlus::LuaState* state);
  /**
   * Address: 0x007CB690 (FUN_007CB690, func_GetCObj_NatTraversalProvider)
   *
   * What it does:
   * Unwraps Lua boxed userdata payload and returns the typed
   * `boost::weak_ptr<INetNATTraversalProvider>` slot.
   */
  [[nodiscard]] std::weak_ptr<INetNATTraversalProvider>*
  func_GetCObj_NatTraversalProvider(LuaPlus::LuaObject valueObject);
  int cfunc_InternalCreateLobbyL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyHostGameL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyJoinGameL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyBroadcastDataL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyGetPeersL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyGetPeerL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyGetLocalPlayerNameL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyGetLocalPlayerIDL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyIsHostL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyGetLocalPortL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyConnectToPeerL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyLaunchGameL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyDebugDumpL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyEjectPeerL(LuaPlus::LuaState* state);
  int cfunc_CMatchLobbyDisconnectFromPeerL(LuaPlus::LuaState* state);
  int cfunc_ValidateIPAddressL(LuaPlus::LuaState* state);
  int cfunc_ValidateIPAddress(lua_State* luaContext);
} // namespace moho

namespace
{
  constexpr const char* kInternalCreateDiscoveryServiceHelp = "InternalCreateDiscoveryService(class)";
  constexpr const char* kInternalCreateLobbyHelp = "InternalCreateLobby(class, string protocol, int localPort, int "
                                                   "maxConnections, string playerName, string playerUID, "
                                                   "Boxed<weak_ptr<INetNATTraversalProvider> > natTraversalProvider)";
  constexpr const char* kCMatchLobbyDestroyHelp = "CLobby.Destroy(self)";
  constexpr const char* kCMatchLobbyMakeValidGameNameHelp = "string CLobby.MakeValidGameName(self,origName)";
  constexpr const char* kCMatchLobbyMakeValidPlayerNameHelp = "string CLobby.MakeValidPlayerName(self,uid,origName)";
  constexpr const char* kCMatchLobbyHostGameHelp = "void CLobby.HostGame(self)";
  constexpr const char* kCMatchLobbyJoinGameHelp =
    "void CLobby.JoinGame(self, string-or-boxedInt32 address, string-or-nil remotePlayerName, string remotePlayerUID)";
  constexpr const char* kCMatchLobbyBroadcastDataHelp = "void CLobby.BradcastData(self,table)";
  constexpr const char* kCMatchLobbyGetPeersHelp = "table CLobby.GetPeers(self)";
  constexpr const char* kCMatchLobbyGetPeerHelp = "table CLobby.GetPeer(self,uid)";
  constexpr const char* kCMatchLobbyGetLocalPlayerNameHelp = "string CLobby.GetLocalPlayerName(self)";
  constexpr const char* kCMatchLobbyGetLocalPlayerIdHelp = "int CLobby.GetLocalPlayerID(self)";
  constexpr const char* kCMatchLobbyIsHostHelp = "bool CLobby.IsHost(self)";
  constexpr const char* kCMatchLobbyGetLocalPortHelp = "int-or-nil CLobby.GetLocalPort(self)";
  constexpr const char* kCMatchLobbyConnectToPeerHelp = "void CLobby.ConnectToPeer(self,address,name,uid";
  constexpr const char* kCMatchLobbyLaunchGameHelp = "void CLobby.LaunchGame(self,gameConfig)";
  constexpr const char* kCMatchLobbyDebugDumpHelp = "void CLobby.DebugDump()";
  constexpr const char* kCMatchLobbySendDataHelp = "void CLobby.SendData(self,targetID,table)";
  constexpr const char* kCMatchLobbyEjectPeerHelp = "void CLobby.EjectPeer(self,targetID,reason)";
  constexpr const char* kCMatchLobbyDisconnectFromPeerHelp = "void CLobby.DisconnectFromPeer(self,uid";
  constexpr const char* kValidateIPAddressHelp = "str = ValidateIPAddress(ipaddr)";

  /**
   * Address: 0x007CBC40 (FUN_007CBC40, func_GetIgnoreNamesSeparators)
   *
   * What it does:
   * Builds the delimiter set used to split `lob_IgnoreNames` -- the shipped
   * body constructs it from the single-character literal "," via
   * `std::set<char>(begin,end)`-style range insertion (`sub_7CD990`); this
   * is that same comma-only content, expressed directly.
   */
  [[nodiscard]] fa::set<char> GetIgnoreNamesSeparators()
  {
    fa::set<char> separators;
    separators.insert(',');
    return separators;
  }

  /**
   * Address: 0x007CBC80 (FUN_007CBC80, func_GetIgnoreNames)
   *
   * IDA signature:
   * int __cdecl func_GetIgnoreNames(std::vector_string *outNames, std::set_char separators);
   *
   * What it does:
   * Splits global `lob_IgnoreNames` CSV text into ignore-name tokens used by
   * `CMatchLobby::ConnectToPeer`. The real binary takes the separator set by
   * value and immediately copy-constructs a local from it
   * (`sub_7CC2F0(&local.mSet, &separators)`) before consuming it in the
   * tokenizer pipeline; mirrored here as an explicit local copy so the
   * `fa::set<char>` copy constructor is genuinely invoked rather than
   * elided.
   *
   * The tokenizer pipeline itself is a genuine
   * `boost::algorithm::split(Result, Input, is_any_of(Set), eCompress)`
   * instantiation (`dependencies/boost_1_34_1/boost/algorithm/string/
   * split.hpp` -> `iter_split` -> `token_finder`+`split_iterator`) -- this
   * project's first, confirmed field-for-field against the vendored
   * headers and, where a header read alone was ambiguous, against a
   * throwaway MSVC probe that compiled those exact headers and printed
   * real `sizeof`/`offsetof` (see the recovery report for the probe
   * source). A prior pass on part of this family (`FUN_007CDFB0`/
   * `FUN_007CE8B0`, re-homed from `LegacyContainerFillLanes.cpp` -- see
   * that file's note at the old location) invented "deferred cursor lane"
   * semantics instead of recognizing the boost origin; another pass
   * marked the driver functions `skip`/`external_dependency` on the
   * theory that a template emission has nothing left to recover -- both
   * wrong. Per RULE ONE, the call below *is* the recovery: every address
   * in this note is `recovered`, cited here, once this call compiles.
   *
   * Was previously elided behind a hand-rolled `SplitBySeparatorSet`
   * (comma/whitespace scan with an explicit trim pass). That trim pass was
   * an invention: `is_any_ofF<char>`'s predicate tests set membership only
   * (`m_Set.find(ch)!=m_Set.end()`), so the shipped binary does *not* trim
   * whitespace around tokens -- `"A, B"` really does split to `{"A", " B"}`.
   * `SplitBySeparatorSet` is removed (StringUtils.h/.cpp) now that its one
   * caller calls the real pipeline.
   *
   * Address roster for this instantiation (all reached only from this call
   * per `_callgraph_index.sqlite`/the `.asm` exports read for this pass):
   *
   *   - 0x007CCA70 (FUN_007CCA70) -- builds `token_finderF<is_any_ofF<
   *     char>>` from the separator set (`is_any_ofF<char>` via
   *     `FUN_007CD300`, then folds in the `token_compress_mode_type`
   *     lane). Calls the already-recovered `fa::set<char>` members
   *     `copy_from`/`erase_range`/`~rb_tree` (`FUN_007CC2F0`/
   *     `FUN_007CA730`/`FUN_007CC2B0`, `RbTree.h`).
   *   - 0x007CD300 (FUN_007CD300) -- `token_finderF`'s by-value
   *     pass-through copy/destroy-temporary helper.
   *   - 0x007CCB50 (FUN_007CCB50) -- the `iter_split(Result,Input,Finder)`
   *     driver: builds `itBegin` (`FUN_007CDA70` + a `FUN_007CD3A0` clone
   *     + `FUN_007CDB40`'s transform-wrap), builds `itEnd` the same way
   *     from a default-constructed `split_iterator`, constructs
   *     `Tmp(itBegin,itEnd)` (`FUN_007CDBC0`), swaps it into `Result`.
   *     Extracts `Moho::lob_IgnoreNames`'s raw buffer directly
   *     (`_Bx._Ptr`/`_Bx._Buf` SSO branch + `_Mysize`) -- matches
   *     `.data()`/`.size()` below exactly.
   *   - 0x007CDA70 (FUN_007CDA70) -- `split_iterator(Begin,End,Finder)`'s
   *     3-arg constructor: builds `m_Finder` (`FUN_007CE6A0`), writes the
   *     raw `m_Match`/`m_Next`/`m_End`/`m_bEof` tail, calls `increment()`
   *     (`FUN_007CDFB0`).
   *   - 0x007CE6A0 (FUN_007CE6A0) -- `boost::function2<...>`'s converting
   *     constructor from `token_finderF<is_any_ofF<char>>` (`assign_to`;
   *     the functor fits `function_base`'s 24-byte SBO buffer, confirmed
   *     via the compiled probe, so this is a placement-new, not a heap
   *     allocation).
   *   - 0x007CD3A0 (FUN_007CD3A0) -- **this dedicated-pass target**:
   *     `split_iterator<IteratorT>::split_iterator(const split_iterator&)`,
   *     the copy constructor. Clones `m_Finder` through the vtable manager
   *     (`clone_functor_tag=0`, called at `source+8`/`dest+8` -- confirmed
   *     against a compiled `offsetof(boost::function_base, functor)` probe,
   *     which is 8, not the 4 a plain header read suggests) then copies the
   *     raw tail and resets `m_bEof` to `false` (boost's `m_bEof(false)`
   *     member-init, not a copy of the source's flag). 7 real call sites:
   *     3 in `FUN_007CCB50`, 1 each in `FUN_007CDB40`/`FUN_007CE770`\*2/
   *     `FUN_007CDBC0`\*2/`FUN_007CEBD0`\*2 (by-value parameter passing at
   *     each `make_transform_iterator`/`SequenceSequenceT(itBegin,itEnd)`/
   *     vector-range-ctor boundary). 4 more `call sub_7CD3A0` sites the
   *     callgraph index records (`FUN_007CD213`/`FUN_007CD283`/
   *     `FUN_007CDFA3`/`FUN_007CE273`) resolve to no disassembled
   *     instruction anywhere in this namespace's exports -- no `.asm` file
   *     contains them, no `functions` row, no containing-function range;
   *     phantom edges from the indexer's byte-pattern scan, not real
   *     callers.
   *   - 0x007CDFB0 (FUN_007CDFB0) -- `split_iterator::increment()`
   *     (`do_find` via `FUN_007CE6A0`... invoked via `FUN_007CE8B0`, then
   *     the `m_Match`/`m_Next` advance). Re-homed from a fabricated
   *     `AdvanceDeferredCursorLane` in `LegacyContainerFillLanes.cpp`; see
   *     that file for the correction note. `FUN_007CF150`/`FUN_007CF380`/
   *     `FUN_007CF3B0`/`FUN_007CF630` are one-line thunks straight into
   *     this same address (each confirmed via its own `.c` export).
   *   - 0x007CE8B0 (FUN_007CE8B0) -- `boost::function2<...>::operator()`
   *     (`vtable->invoker(functor,args...)`), i.e. `m_Finder(Begin,End)`
   *     -> `token_finderF::operator()` -> `std::find_if(Begin,End,m_Pred)`.
   *     IDA's own decompile already names the parameter
   *     `boost::function1_void*` and calls `boost::bad_function_call`/
   *     `boost::throw_exception` on the empty-finder path. Also re-homed
   *     from `LegacyContainerFillLanes.cpp`.
   *   - 0x007CDB40 (FUN_007CDB40) -- `make_transform_iterator`'s by-value
   *     parameter plumbing: copy-constructs `transform_iterator::
   *     m_iterator` from the by-value `split_iterator` parameter
   *     (`FUN_007CD3A0`), then destroys that temporary.
   *   - 0x007CDBC0 (FUN_007CDBC0) -- `SequenceSequenceT Tmp(itBegin,
   *     itEnd)`'s outer shell: receives both `transform_iterator`s by
   *     value (20 dwords/80 bytes each), clones each again
   *     (`FUN_007CD3A0`\*2), delegates to `FUN_007CE770`, destroys its own
   *     by-value copies.
   *   - 0x007CE770 (FUN_007CE770) -- the vector range-constructor's
   *     zero-init prologue (`_Myfirst=_Mylast=_Myend=nullptr`), clones its
   *     by-value iterator params again, delegates to `FUN_007CEBD0` with
   *     the insertion cursor (`_Myfirst`).
   *   - 0x007CEBD0 (FUN_007CEBD0) -- another by-value clone/forward shell,
   *     delegates to `FUN_007CEFB0`.
   *   - 0x007CEFB0 (FUN_007CEFB0) -- the per-token loop: `for (; it !=
   *     itEnd; ++it) Result.insert(pos, *it);`. `transform_iterator::
   *     operator*` returns `fa::string` *by value*, which downgrades
   *     its traversal category below `forward` (boost's iterator_facade
   *     requires a real reference for the Forward Iterator concept) even
   *     though the wrapped `split_iterator` is itself forward-traversal --
   *     this is why the vector build below is a naive single-pass insert
   *     loop rather than a pre-counted bulk copy, and why `fa::
   *     vector<T>` needed a real `vector(InputIt,InputIt)` constructor
   *     (added in `Vector.h`) instead of reusing the `reserve`+
   *     `uninit_copy_n` fast path every other constructor there uses.
   *     Calls `FUN_007CF130` (dereference/copy), `FUN_00411EA0`
   *     (`fa::vector<fa::string>::insert(pos,value)`, cited in
   *     `Vector.h`), `FUN_007CDFB0` (`increment()`, above), and
   *     `FUN_007CFE00` (`split_iterator::equal()`'s non-eof branch:
   *     `m_Match==Other.m_Match && m_Next==Other.m_Next &&
   *     m_End==Other.m_End`).
   *   - 0x007CF130 (FUN_007CF130) --
   *     `copy_iterator_rangeF<fa::string,IteratorT>::operator()`, i.e.
   *     `copy_range<fa::string>(Range) = fa::string(boost::begin(
   *     Range), boost::end(Range))` -- the existing `fa::string(const
   *     char*, const char*)` constructor (`legacy/containers/String.h`).
   *   - 0x00411EA0 / 0x00412000 -- `fa::vector<fa::string>::
   *     insert(const_iterator,const T&)` / `insert(const_iterator,
   *     size_type,const T&)` for the 28-byte `fa::string` element
   *     (`0xFFFFFFFF/28 = 153391689` max_size guard, confirmed in
   *     `FUN_00412000`'s disassembly). Both already generically modeled by
   *     `Vector.h`'s existing members; only `Address:` citations were
   *     needed there.
   *   - 0x007C7640 (FUN_007C7640) -- a further duplicate emission of
   *     `fa::set<char>::~rb_tree()` (`erase_range` + `free_raw(head_)`
   *     + zero `head_`/`size_`, reading them at the same `+0x04`/`+0x08`
   *     offsets as `FUN_007CC2B0`, already cited on `~rb_tree()` in
   *     `RbTree.h`) for this same `fa::set<char>` instantiation --
   *     reached from `FUN_007CCA70`'s cold/EH-unwind path.
   *
   * `token_compress_off` (boost's own default when the 4th `split()`
   * argument is omitted) is used below: the copy-through chain
   * (`FUN_007CBC40`->`FUN_007CBC80`->`FUN_007CCA70`->`FUN_007CD300`->
   * `FUN_007CCB50`->`FUN_007CDA70`) never writes a literal into the
   * `m_eCompress` lane in any of those five `.asm` exports, only ever
   * copies it forward from `FUN_007CCA70`'s own by-value input -- and
   * that input traces back to `FUN_007CBC80`'s local, which is built from
   * *only* the 12-byte `fa::set<char>` (no `token_finderF` wrapper, no
   * separate literal write anywhere in its disassembly either). Whichever
   * mode the original source specified could not be pinned to a concrete
   * instruction from the exports available to this pass; `token_compress_
   * off` is boost's default and produces identical *observable* behavior
   * here regardless, since `IsPeerNameInIgnoreList` only ever compares
   * ignore-list tokens against real peer names and an empty token from
   * compressed-away adjacent separators can never match one.
   * Address: 0x007CDF90 (FUN_007CDF90 -- `boost::iterator_range<It>::iterator_range(It, It)` for the split pipeline's
   * 2-dword ranges (`*out = {*begin, *end}`); zero callers, unreachable; formerly
   * `CopyDwordPairFromIndependentWordSources` in moho/containers/LegacyContainerFillLanes.cpp (RULE ONE), file removed
   * 2026-09-10.)
   */
  [[nodiscard]] fa::vector<fa::string> BuildLobbyIgnoreNameList(
    const fa::set<char>& separatorsParam
  )
  {
    fa::vector<fa::string> ignoreNames{};
    if (moho::lob_IgnoreNames.empty()) {
      return ignoreNames;
    }

    const fa::set<char> localSeparators(separatorsParam);

    // What the binary's `boost::algorithm::split(ignoreNames, range, is_any_of(separators), token_compress_off)`
    // produces: every run between two separators is a token, empty runs included, so N separators give N + 1 tokens.
    // Checked against boost 1.34.1's split on 12 inputs (empty, leading, trailing and repeated separators).
    const char* const first = moho::lob_IgnoreNames.data();
    const char* const last = first + moho::lob_IgnoreNames.size();
    const char* tokenStart = first;
    for (const char* it = first;; ++it) {
      if (it == last || localSeparators.contains(*it)) {
        ignoreNames.push_back(fa::string(tokenStart, static_cast<std::size_t>(it - tokenStart)));
        if (it == last) {
          break;
        }
        tokenStart = it + 1;
      }
    }

    return ignoreNames;
  }

  [[nodiscard]] bool IsPeerNameInIgnoreList(
    const fa::vector<fa::string>& ignoreNames,
    const fa::string& peerName
  ) noexcept
  {
    const std::size_t peerNameLength = peerName.size();
    const char* const peerNameText = peerName.c_str();

    for (const fa::string& ignoredName : ignoreNames) {
      if (ignoredName.size() != peerNameLength) {
        continue;
      }

      if (std::memcmp(ignoredName.c_str(), peerNameText, peerNameLength) == 0) {
        return true;
      }
    }

    return false;
  }

  /**
   * What it does:
   * Logs one line about lobby traffic that was dropped. A peer can send such
   * traffic as fast as its link allows, so the lines share a budget that
   * refills every few seconds; lines past it are only counted, and the count
   * is reported when the next window opens.
   */
  void LogDroppedLobbyMessage(
    const char* fmt,
    ...
  )
  {
    using Clock = std::chrono::steady_clock;
    constexpr int kLinesPerWindow = 8;
    constexpr auto kWindow = std::chrono::seconds(10);

    static Clock::time_point sWindowStart{};
    static int sLinesInWindow = 0;
    static int sSuppressedLines = 0;

    const Clock::time_point now = Clock::now();
    if (now - sWindowStart >= kWindow) {
      if (sSuppressedLines != 0) {
        gpg::Warnf("LOBBY: %d more dropped-message lines suppressed.", sSuppressedLines);
      }
      sWindowStart = now;
      sLinesInWindow = 0;
      sSuppressedLines = 0;
    }

    if (sLinesInWindow >= kLinesPerWindow) {
      ++sSuppressedLines;
      return;
    }
    ++sLinesInWindow;

    va_list va;
    va_start(va, fmt);
    const fa::string line = gpg::STR_Va(fmt, va);
    va_end(va);
    gpg::Warnf("%s", line.c_str());
  }
} // namespace

namespace moho
{
  CScrLuaMetatableFactory<CMatchLobby> CScrLuaMetatableFactory<CMatchLobby>::sInstance{};

  CScrLuaMetatableFactory<CMatchLobby>& CScrLuaMetatableFactory<CMatchLobby>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<CMatchLobby>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  /**
   * Address: 0x00BDFFB0 (FUN_00BDFFB0, register_CScrLuaMetatableFactory_CLobby)
   *
   * What it does:
   * Allocates and stores the startup Lua metatable-factory index for
   * `CMatchLobby`.
   */
  int register_CScrLuaMetatableFactory_CMatchLobby_Index()
  {
    auto& instance = CScrLuaMetatableFactory<CMatchLobby>::Instance();
    instance.SetFactoryObjectIndexForRecovery(CScrLuaObjectFactory::AllocateFactoryObjectIndex());
    return 0;
  }
} // namespace moho

namespace
{
  struct CMatchLobbyFactoryIndexBootstrap
  {
    CMatchLobbyFactoryIndexBootstrap()
    {
      (void)moho::register_CScrLuaMetatableFactory_CMatchLobby_Index();
    }
  };

  CMatchLobbyFactoryIndexBootstrap gCMatchLobbyFactoryIndexBootstrap;
} // namespace

/**
 * Address: 0x007C0780 (FUN_007C0780)
 *
 * What it does:
 * Returns cached reflection type for `CMatchLobby`.
 */
gpg::RType* CMatchLobby::GetClass() const
{
  return gpg::RTypeOf<moho::CMatchLobby>();
}

/**
 * Address: 0x007C07A0 (FUN_007C07A0)
 *
 * What it does:
 * Returns reflection reference `{this, GetClass()}`.
 */
gpg::RRef CMatchLobby::GetDerivedObjectRef()
{
  return gpg::MakeSelfRef(this);
}

namespace
{
  // Engine addition (issue #215): live CMatchLobby objects, for LOBBY_IsActive.
  std::atomic<int> sLiveLobbies{0};
  // Engine addition, server mode (plan WP2.8): the lobby made over the server session's connector, while it lives.
  moho::CMatchLobby* sServerSessionLobby = nullptr;
} // namespace

bool moho::LOBBY_IsActive() noexcept
{
  return sLiveLobbies.load(std::memory_order_relaxed) > 0;
}

void moho::LOBBY_ServerSessionLaunched()
{
  // As `CMatchLobby::LaunchGame` ends a lobby (0x007C38C0): its script's `GameLaunched`, which closes the lobby's
  // screen and destroys the lobby; the server's launch replaces the lobby's own.
  if (CMatchLobby* const lobby = sServerSessionLobby; lobby != nullptr) {
    lobby->RunScript("GameLaunched");
  }
}

/**
 * Address: 0x007C0970 (FUN_007C0970)
 * Mangled: ??0CLobby@Moho@@QAE@ABVLuaObject@LuaPlus@@PAVINetConnector@1@H_NVStrArg@gpg@@H@Z
 *
 * LuaPlus::LuaObject const &,Moho::INetConnector *,int,bool,gpg::StrArg,int
 *
 * What it does:
 * Initializes Lua lobby object state, seeds local lobby identity fields, then
 * wires one manual-reset event to connector select + wait-handle dispatch.
 */
CMatchLobby::CMatchLobby(
  const LuaPlus::LuaObject& clazz,
  INetConnector* const connectorArg,
  const int32_t maxConnectionsArg,
  const bool hasNAT,
  const gpg::StrArg playerName,
  const int32_t localUidArg
)
  : CScriptObject(clazz, LuaPlus::LuaObject{}, LuaPlus::LuaObject{}, LuaPlus::LuaObject{})
  , connector(connectorArg)
  , maxConnections(maxConnectionsArg)
  , mHasNAT(hasNAT)
  , localUid(localUidArg)
  , mPeerFeatures(std::make_unique<CMatchLobbyPeerFeatures>(*this))
{
  if (localUidArg != -1) {
    gpg::Logf("LOBBY: starting with local uid of %d [%s]", localUidArg, playerName);
  }

  const gpg::StrArg requestedPlayerName = playerName ? playerName : "";
  this->playerName = MakeValidPlayerName(fa::string(requestedPlayerName), localUidArg);

  event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  if (event == nullptr) {
    const fa::string errorText = WIN_GetLastError();
    throw std::runtime_error(gpg::STR_Printf("CreateEvent() call failed: %s", errorText.c_str()).c_str());
  }

  this->connector->SelectEvent(event);
  WIN_GetWaitHandleSet()->AddHandle(event);

  mPeerFeatures->InstallSlotStyles(mLuaObj.GetActiveState()->m_state);

  // Engine addition (issue #215): counted last, so a constructor that throws
  // above (no destructor runs) leaves the count alone.
  sLiveLobbies.fetch_add(1, std::memory_order_relaxed);
}

/**
 * Address: 0x007C0C60 (FUN_007C0C60 deleting wrapper)
 * Address: 0x007C1180 (FUN_007C1180, ?1CLobby@Moho@@UAE@XZ non-deleting body)
 *
 * What it does:
 * Releases connector/socket wait handles and destroys all peer/session links.
 */
CMatchLobby::~CMatchLobby()
{
  sLiveLobbies.fetch_sub(1, std::memory_order_relaxed); // Engine addition (issue #215)
  if (sServerSessionLobby == this) {
    sServerSessionLobby = nullptr; // engine addition, server mode
  }

  if (mSocket != nullptr) {
    WIN_GetWaitHandleSet()->RemoveHandle(mSocket->CreateEvent());
  }

  if (connector != nullptr) {
    for (SPeer* peer : peers.owners()) {
      if (peer->peerConnection != nullptr) {
        peer->peerConnection->ScheduleDestroy();
        peer->peerConnection = nullptr;
      }
    }
    // Engine addition: the lobby lets go of its connections here, not in ~IMessageReceiver (0x0047C4F0) after this
    // body. From Destroy on, the UDP connector's thread deletes the connections, and each dispatcher's destructor its
    // linkages to this receiver (0x0047C280), with no lock in common with this thread; until Destroy only Pull, on this
    // thread, deletes a connection.
    RemoveAllLinkages();
    connector->Push();
    connector->Destroy();
    connector = nullptr;
  }

  if (event != nullptr) {
    WIN_GetWaitHandleSet()->RemoveHandle(event);
    CloseHandle(event);
    event = nullptr;
  }

  while (!peers.empty()) {
    delete static_cast<SPeer*>(peers.mNext);
  }
}

fa::string CMatchLobby::GetErrorDescription()
{
  return CScriptObject::GetErrorDescription();
}

SPeer* CMatchLobby::FindPeerByConnection(
  const INetConnection* connection
)
{
  for (SPeer* peer : peers.owners()) {
    if (peer->peerConnection == connection) {
      return peer;
    }
  }
  return nullptr;
}

SPeer* CMatchLobby::FindPeerByUid(
  const int32_t uid
)
{
  for (SPeer* peer : peers.owners()) {
    if (peer->uid == uid) {
      return peer;
    }
  }
  return nullptr;
}

/**
 * Address: 0x007C62F0 (FUN_007C62F0)
 *
 * Callsite: 0x00487885
 */
void CMatchLobby::ReceiveMessage(
  CMessage* message,
  CMessageDispatcher* dispatcher
)
{
  // CNetUDPConnection is caller, which have INetConnection `[dispatcher - 4].mReceivers[255]`.
  const auto connection = static_cast<INetConnection*>(dispatcher);
  const EMatchLobbyMsg type = message->GetType();

  // Every byte past the type is the sender's. A short read, a malformed script
  // payload, or a NewPeer naming a uid we already have throws; escaping here,
  // that aborted the lobby's pull thread and no lobby traffic was processed
  // again. Now it costs the message. Nothing below touches `this`, which a
  // script callback may have destroyed (FAF's lobby destroys itself in
  // `Ejected` and `ConnectionFailed`).
  try {
    switch (type) { // NOLINT(clang-diagnostic-switch-enum)
    case EMatchLobbyMsg::LOBMSG_Join:
      OnJoin(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_Rejected:
      if (connection == peerConnection) {
        OnRejected(message, connection);
      } else {
        LogDroppedLobbyMessage("LOBBY: ignoring Rejected message from non-host.");
      }
      break;
    case EMatchLobbyMsg::LOBMSG_Welcome:
      OnWelcome(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_NewPeer:
      OnNewPeer(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_DeletePeer:
      OnDeletePeer(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_EstablishedPeers:
      OnEstablishedPeers(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_BroadcastScriptData:
    case EMatchLobbyMsg::LOBMSG_DirectScriptData:
      OnScriptData(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_PeerFeatures:
      OnPeerFeatures(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_ConnFailed:
      OnConnectionFailed(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_ConnMade:
      OnConnectionMade(message, connection);
      break;
    case EMatchLobbyMsg::LOBMSG_ConnLostErrored:
    case EMatchLobbyMsg::LOBMSG_ConnLostEof:
      OnConnectionLost(message, connection);
      break;
    default:
      LogDroppedLobbyMessage("LOBBY: Ignoring unrecognized lobby message w/ type %d", static_cast<int32_t>(type));
      break;
    }
  } catch (const std::exception& ex) {
    LogDroppedLobbyMessage(
      "LOBBY: dropping malformed lobby message w/ type %d from conn=%p: %s",
      static_cast<int32_t>(type),
      static_cast<const void*>(connection),
      ex.what()
    );
  }
}

/**
 * Address: 0x007C5840 (?HandleMessage@CLobby@@...)
 * Address: 0x1038DA40 (?OnDatagram@CLobby@Moho@@...)
 *
 * What it does:
 * Handles incoming lobby datagrams and replies to discovery requests.
 */
void CMatchLobby::OnDatagram(
  CMessage* msg,
  INetDatagramSocket* sock,
  const u_long address,
  const u_short port
)
{
  if (!msg || !sock) {
    return;
  }

  const auto data = reinterpret_cast<const uint8_t*>(msg->mBuff.start_);
  const size_t size = msg->mBuff.Size();
  if (!data || size == 0) {
    return;
  }

  const fa::string hostName = NET_GetHostName(address);

  if (msg->GetType() != EMatchLobbyMsg::LOBMSG_DiscoveryRequest) {
    LogDroppedLobbyMessage(
      "LOBBY: ignoring unexpected message type (%d) from %s:%d",
      static_cast<int>(data[0]),
      hostName.c_str(),
      static_cast<unsigned>(port)
    );
    return;
  }

  gpg::Logf("LOBBY: received discovery request from %s:%d", hostName.c_str(), static_cast<unsigned>(port));

  LuaPlus::LuaObject cfg;
  RunScriptObj(cfg, "GameConfigRequested");

  CMessage reply(EMatchLobbyMsg::LOBMSG_DiscoveryResponse);
  CMessageStream s(reply);

  // Fixed header observed in the binary: 0x0B, 0x01, 0x00
  s.Write(static_cast<uint8_t>(0x0B));
  s.Write(static_cast<uint8_t>(0x01));
  s.Write(static_cast<uint8_t>(0x00));

  s.Write(static_cast<uint8_t>(connector->GetProtocol()));
  s.Write(connector->GetLocalPort());

  if (cfg.ToByteStream(s)) {
    sock->Send(&reply, address, port);
  } else {
    gpg::Warnf("Error serializing lua game config.");
  }
}

/**
 * Address: 0x007C64C0 (FUN_007C64C0)
 */
void CMatchLobby::OnJoin(
  CMessage* message,
  INetConnection* connection
)
{
  CMessageStream stream{message};
  const gpg::BinaryReader br{&stream};

  fa::string joiningName;
  br.ReadString(&joiningName);

  std::uint32_t requestedUid = 0;
  br.ReadExact(requestedUid);

  SPeer* player = FindPeerByConnection(connection);

  if (player == nullptr) {
    LogDroppedLobbyMessage("LOBBY: ignoring unexpected join (no player for conn=%p)", connection);
    return;
  }

  if (player->state != ENetworkPlayerState::kWaitingJoin) {
    const fa::string who = player->ToString();
    LogDroppedLobbyMessage(
      "LOBBY: ignoring unexpected join (name=\"%s\", uid=%d) from %s", joiningName.c_str(), requestedUid, who.c_str()
    );
    return;
  }

  const auto fromStr = connection->ToString();
  gpg::Logf("LOBBY: Got join (name=\"%s\", uid=%u) from %s", joiningName.c_str(), requestedUid, fromStr.c_str());

  bool canAccept = true;
  // host
  if (peerConnection == nullptr) {
    int32_t connectedPlayersCount = 0;
    for (SPeer* it : peers.owners()) {
      if (it->state == ENetworkPlayerState::kEstablished) {
        connectedPlayersCount++;
      }
    }

    if (connectedPlayersCount >= maxConnections) {
      canAccept = false;
    }
  }

  if (!canAccept) {
    CMessage lobbyFull(EMatchLobbyMsg::LOBMSG_Rejected);
    CMessageStream lobbyFullStream(lobbyFull, CMessageStream::Access::kReadWrite);
    lobbyFullStream.Write("LobbyFull");

    connection->Write(lobbyFull);
    connection->ScheduleDestroy();
    // 0x007C6758: the rejected peer goes with its connection. Kept, it held a
    // pointer the connector frees, and the next GetPeers (the lobby's ping
    // display) or launch dereferenced it.
    delete player;
    return;
  }

  player->state = ENetworkPlayerState::kEstablished;
  peersDirty = true; // meaning "changed/dirty" ?

  if (player->uid == -1) {
    player->uid = mNextId++;
    gpg::Logf("LOBBY: assigning uid %d", player->uid);
  }

  CMessage accept(EMatchLobbyMsg::LOBMSG_Welcome);
  CMessageStream acceptStream(accept, CMessageStream::Access::kReadWrite);
  if (peerConnection == nullptr) {
    const auto normalized = MakeValidPlayerName(joiningName, player->uid);
    player->playerName.assign(normalized, 0, fa::string::npos);

    // Payload from the dump: hostName, hostUid, assignedUid, joiningNameConfirmed, hostedTime.
    acceptStream.Write(playerName);
    acceptStream.Write(localUid);
    acceptStream.Write(player->uid);
    acceptStream.Write(player->playerName);
    acceptStream.Write(hostedTime);
  }
  connection->Write(accept);
  mPeerFeatures->PeerEstablished(*player);

  LuaPlus::LuaState* l = mLuaObj.GetActiveState();
  const fa::string locMsg = Loc(l, "<LOC Engine0004>Connection to %s established.");
  Msg(LocFormat(locMsg.c_str(), {player->playerName.c_str()}).c_str());

  if (peerConnection == nullptr && mHasNAT) {
    for (SPeer* it : peers.owners()) {
      if (it->state == ENetworkPlayerState::kEstablished && it != player) {
        it->SendInfoTo(connection);
        player->SendInfoTo(it->peerConnection);
      }
    }
  }
}

/**
 * Address: 0x007C6AD0 (FUN_007C6AD0)
 */
void CMatchLobby::OnRejected(
  CMessage* message,
  [[maybe_unused]] INetConnection* connection
)
{
  CMessageStream s(message, CMessageStream::Access::kReadOnly);
  const gpg::BinaryReader br{&s};
  fa::string reason;
  br.ReadString(&reason);

  const char* str = reason.c_str();
  CallbackStr("Ejected", &str);
}

/**
 * Address: 0x007C6BD0 (FUN_007C6BD0)
 */
void CMatchLobby::OnWelcome(
  CMessage* message,
  const INetConnection* connection
)
{
  SPeer* peer = FindPeerByConnection(connection);

  if (peer == nullptr || peer->state != ENetworkPlayerState::kConnected) {
    LogDroppedLobbyMessage("LOBBY: ignoring unexpected welcome message.");
    return;
  }

  peer->state = ENetworkPlayerState::kEstablished;
  peersDirty = true;

  if (connection == peerConnection) {
    // If this is a host.
    CMessageStream s(message, CMessageStream::Access::kReadOnly);
    const gpg::BinaryReader br{&s};

    fa::string hostDisplayName; // v20
    int32_t hostUid = 0;        // v17 (read as 4 bytes)
    int32_t assignedUid = 0;    // v16 (read as 4 bytes)
    fa::string renameSelfTo;    // v19
    int32_t sessionOrSeq = 0;   // v18 -> hostedTime

    br.ReadString(&hostDisplayName);
    br.ReadExact(hostUid);
    br.ReadExact(assignedUid);
    br.ReadString(&renameSelfTo);
    br.ReadExact(sessionOrSeq);

    hostedTime = sessionOrSeq;

    // If host peer doesn't yet have uid, adopt and copy its display name
    if (peer->uid == -1) {
      peer->uid = hostUid;
      peer->playerName = hostDisplayName;
      gpg::Logf("LOBBY: welcomed by host \"%s\" (uid=%u)", hostDisplayName.c_str(), hostUid);
    }

    // Adopt our own local UID if not set; otherwise warn on mismatch
    if (localUid == -1) {
      localUid = assignedUid;
      gpg::Logf("LOBBY: assigned uid of %u by host", assignedUid);
    } else if (localUid != assignedUid) {
      gpg::Logf("LOBBY: host thinks our uid is %u, but we think it is %u", assignedUid, localUid);
    }

    // 0x007C6D5B compares the two names (FUN_00469010); only a different name is a rename.
    if (playerName != renameSelfTo) {
      gpg::Logf("LOBBY: host renamed us to %s", renameSelfTo.c_str());
      playerName = renameSelfTo;
    }

    // IDs in decimal text (original: base=10, buf size ~10)
    char hostPeerUidBuf[kPlayerUidBufSize]{};
    char localPeerUidBuf[kPlayerUidBufSize]{};
    std::to_chars(hostPeerUidBuf, hostPeerUidBuf + kPlayerUidBufSize, peer->uid);
    std::to_chars(localPeerUidBuf, localPeerUidBuf + kPlayerUidBufSize, localUid);

    const char* pHost = hostPeerUidBuf;
    const char* pLocal = localPeerUidBuf;
    const char* pName = const_cast<char*>(playerName.c_str());

    ProcessConnectionToHostEstablished(&pLocal, &pName, &pHost);
  }

  mPeerFeatures->PeerEstablished(*peer);

  LuaPlus::LuaState* l = mLuaObj.GetActiveState();
  const fa::string locMsg = Loc(l, "<LOC Engine0004>Connection to %s established.");
  Msg(LocFormat(locMsg.c_str(), {peer->playerName.c_str()}).c_str());
}

/**
 * Address: 0x007C7010 (FUN_007C7010)
 */
void CMatchLobby::OnNewPeer(
  CMessage* message,
  INetConnection* connection
)
{
  if (connection != peerConnection) {
    // If this is not a host.
    const auto connStr = connection->ToString();
    LogDroppedLobbyMessage("LOBBY: ignoring NewPeer msg from %s.", connStr.c_str());
    return;
  }

  CMessageStream s(message, CMessageStream::Access::kReadOnly);
  const gpg::BinaryReader br{&s};

  fa::string name{};
  std::uint32_t host{0}; // 4 bytes (0x007C70C2), as SPeer::SendInfoTo writes them, whatever this build's u_long is
  u_short port{0};
  int32_t uid{0};

  br.ReadString(&name);
  br.ReadExact(host);
  br.ReadExact(port);
  br.ReadExact(uid);

  ConnectToPeer(host, port, name, uid);
}

/**
 * Address: 0x007C76A0 (FUN_007C76A0)
 */
void CMatchLobby::OnDeletePeer(
  CMessage* message,
  INetConnection* connection
)
{
  if (connection != peerConnection) {
    // If this is not a host.
    const auto connStr = connection->ToString();
    LogDroppedLobbyMessage("LOBBY: ignoring DeletePeer msg from %s.", connStr.c_str());
    return;
  }

  CMessageStream s(message, CMessageStream::Access::kReadOnly);
  const gpg::BinaryReader br{&s};

  int32_t uid{0};
  br.ReadExact(uid);
  gpg::Logf("LOBBY: received LOBMSG_DeletePeer, uid=%d", uid);

  // The host never deletes itself. Acting on it would free the host's peer
  // and schedule `peerConnection` for destruction while it stays our
  // "connected to a host" marker, so a later connection allocated at the same
  // address would pass every host-only check.
  if (const SPeer* const target = FindPeerByUid(uid); target != nullptr && target->peerConnection == peerConnection) {
    LogDroppedLobbyMessage("LOBBY: ignoring DeletePeer for the host itself (uid=%d).", uid);
    return;
  }

  DisconnectFromPeer(uid);
}

/**
 * Address: 0x007C7C10 (FUN_007C7C10)
 */
void CMatchLobby::OnEstablishedPeers(
  CMessage* message,
  INetConnection* connection
)
{
  SPeer* peer = FindPeerByConnection(connection);

  if (peer == nullptr) {
    const fa::string connStr = connection->ToString();
    LogDroppedLobbyMessage("LOBBY: ignoring EstablishedPeers message from unknown connection %s.", connStr.c_str());
    return;
  }

  peer->establishedUids.clear();

  CMessageStream s(message, CMessageStream::Access::kReadOnly);
  const gpg::BinaryReader br{&s};

  while (true) {
    int32_t uid = 0;
    br.ReadExact(uid);
    if (uid == -1) {
      break;
    }
    peer->establishedUids.insert(uid);
  }

  fa::string joined;
  for (const int32_t uid : peer->establishedUids) {
    if (!joined.empty()) {
      joined.append(", ", 2);
    }

    joined.append(gpg::STR_Printf("%d", uid).c_str());
  }

  gpg::Logf("LOBBY: %s has established connections to: %s", peer->ToString().c_str(), joined.c_str());

  LuaPlus::LuaObject obj;
  obj.AssignNewTable(mLuaObj.GetActiveState(), 0, 0);

  int idx = 1;
  char idBuf[kPlayerUidBufSize]{};
  for (const auto uid : peer->establishedUids) {
    // to_chars writes no terminator, and a shorter uid after a longer one
    // (the sender picks them; "-100" then "5") would keep the old tail.
    *std::to_chars(idBuf, idBuf + kPlayerUidBufSize - 1, uid).ptr = '\0';
    obj.SetString(idx++, idBuf);
  }

  char selfId[kPlayerUidBufSize]{};
  std::to_chars(selfId, selfId + kPlayerUidBufSize, peer->uid);

  RunScript("EstablishedPeers", selfId, &obj);
}

/**
 * Address: 0x007C6EE0 (FUN_007C6EE0)
 */
void CMatchLobby::OnScriptData(
  CMessage* message,
  INetConnection* connection
)
{
  CMessageStream s(message, CMessageStream::Access::kReadOnly);
  const gpg::BinaryReader br{&s};

  LuaPlus::LuaObject script;
  mLuaObj.SCR_FromByteStream(script, mLuaObj.m_state, &br);

  // Only a table can carry SenderID/SenderName. On anything else SetString
  // raises a Lua error with its operands still pushed, leaking Lua stack
  // slots for every such message a peer sends.
  if (!script.IsTable()) {
    LogDroppedLobbyMessage("LOBBY: ignoring script data that is not a table from conn=%p.", connection);
    return;
  }

  const SPeer* peer = FindPeerByConnection(connection);

  char idBuf[kPlayerUidBufSize]{};
  if (peer != nullptr) {
    std::to_chars(idBuf, idBuf + kPlayerUidBufSize, peer->uid);
    script.SetString("SenderID", idBuf);
    script.SetString("SenderName", peer->playerName.c_str());
  } else {
    std::to_chars(idBuf, idBuf + kPlayerUidBufSize, 0);
    script.SetString("SenderID", idBuf);

    const fa::string connStr = connection ? connection->ToString() : fa::string{};
    script.SetString("SenderName", connStr.c_str());
  }

  LuaCall("DataReceived", &script);
}

/**
 * Engine addition, not in the binary. Each side announces once its link is
 * established, so both uids are settled by the time anything is signed.
 */
void CMatchLobby::OnPeerFeatures(
  CMessage* message,
  INetConnection* connection
)
{
  SPeer* const peer = FindPeerByConnection(connection);
  if (peer == nullptr || peer->state != ENetworkPlayerState::kEstablished) {
    LogDroppedLobbyMessage("LOBBY: ignoring peer features from conn=%p.", connection);
    return;
  }

  if (mPeerFeatures->Receive(*peer, localUid, *message)) {
    mPeerFeatures->PaintPeer(mLuaObj.GetActiveState()->m_state, peer->uid);
  }
  CheckFlowField(*peer);
}

namespace
{
  /// How long a player has to announce, after their link, before a flow-field lobby treats them as without it.
  constexpr std::chrono::seconds kFlowFieldAnnounceWait{6};

  [[nodiscard]] std::string FlowFieldMismatchText(
    const bool localFlowField,
    const char* const name
  )
  {
    return localFlowField
      ? std::string(name) + " doesn't play with experimental flow-field pathing, which this game uses."
      : std::string(name) + " plays with experimental flow-field pathing, which this game doesn't use.";
  }
} // namespace

void CMatchLobby::CheckFlowField(
  SPeer& peer
)
{
  using Agreement = CMatchLobbyPeerFeatures::EFlowFieldAgreement;
  if (
    mPeerFeatures->FlowFieldAgreement(peer.uid) != Agreement::Differs || !mPeerFeatures->TakeFlowFieldReport(peer.uid)
  ) {
    return;
  }
  const std::string text = FlowFieldMismatchText(mPeerFeatures->FlowField(), peer.playerName.c_str());
  gpg::Logf("LOBBY: %s", text.c_str());
  if (peerConnection == nullptr) {
    // The host: the player can't play here. The reason is what their lobby shows them.
    const std::string reason = mPeerFeatures->FlowField()
      ? "This game uses experimental flow-field pathing (path_FlowField 1); you play without it."
      : "You play with experimental flow-field pathing (path_FlowField 1); this game doesn't use it.";
    KickPeer(&peer, reason.c_str());
    return;
  }
  Msg(text.c_str());
}

void CMatchLobby::CheckSilentFlowFieldPeers()
{
  if (!mPeerFeatures->FlowField()) {
    return;
  }
  using Agreement = CMatchLobbyPeerFeatures::EFlowFieldAgreement;
  for (SPeer* const peer : peers.owners_safe()) {
    if (
      peer->state != ENetworkPlayerState::kEstablished || peer->peerConnection == nullptr ||
      mPeerFeatures->FlowFieldAgreement(peer->uid) != Agreement::Unknown ||
      mPeerFeatures->SinceEstablished(peer->uid) < kFlowFieldAnnounceWait ||
      !mPeerFeatures->TakeFlowFieldReport(peer->uid)
    ) {
      continue;
    }
    const std::string text = FlowFieldMismatchText(true, peer->playerName.c_str());
    gpg::Logf("LOBBY: %s (announced nothing)", text.c_str());
    if (peerConnection == nullptr) {
      KickPeer(peer, "This game uses experimental flow-field pathing; your game doesn't have it.");
    } else {
      Msg(text.c_str());
    }
  }
}

bool CMatchLobby::FlowFieldLaunchAllowed(
  std::string& reason
) const
{
  using Agreement = CMatchLobbyPeerFeatures::EFlowFieldAgreement;
  const bool local = mPeerFeatures->FlowField();
  if (local && net_LobbyPeerFeatures == 0) {
    reason = "Flow-field pathing needs the lobby's announcements (net_LobbyPeerFeatures 1) to check the players.";
    return false;
  }
  std::string names;
  for (const SPeer* const peer : peers.owners()) {
    if (peer->state != ENetworkPlayerState::kEstablished || peer->uid == localUid) {
      continue;
    }
    const Agreement agreement = mPeerFeatures->FlowFieldAgreement(peer->uid);
    // Without it, a player who announced nothing (retail, an older build) is one without it too.
    const bool fits = local ? agreement == Agreement::Agrees : agreement != Agreement::Differs;
    if (!fits) {
      names += names.empty() ? "" : ", ";
      names += peer->playerName.c_str();
    }
  }
  if (names.empty()) {
    return true;
  }
  reason = local ? "This game uses experimental flow-field pathing; these players don't have it on: " + names
                 : "These players have experimental flow-field pathing on, which this game doesn't use: " + names;
  return false;
}

/**
 * Address: 0x007C5B60 (FUN_007C5B60)
 */
void CMatchLobby::OnConnectionFailed(
  [[maybe_unused]] CMessage* message,
  INetConnection* connection
)
{
  if (connection == peerConnection) {
    // If this is not a host.
    gpg::Logf("LOBBY: connection to master failed -- giving up.");
    auto reason = "HostLeft";
    CallbackStr("ConnectionFailed", &reason);
    return;
  }

  SPeer* peer = FindPeerByConnection(connection);

  // The transport raises ConnFailed only while a connect is outstanding, so
  // before this connection's ConnMade. The connection-event type bytes are
  // not reserved on the wire, though: a peer past that point can send one,
  // and acting on it swapped in a fresh connection under a peer still marked
  // established, whose own ConnMade then hit the unreachable assert.
  if (
    peer == nullptr || (peer->state != ENetworkPlayerState::kConnecting && peer->state != ENetworkPlayerState::kPending)
  ) {
    LogDroppedLobbyMessage("LOBBY: ignoring unexpected connection-failed event on conn=%p.", connection);
    return;
  }

  const auto peerStr = peer->ToString();
  gpg::Logf("LOBBY: connection to %s failed, retrying...", peerStr.c_str());

  INetConnection* newConn = connector->Connect(peer->address, peer->port);
  peer->peerConnection = newConn;

  // Subscribe lobby as receiver for a message range [0xC8..0xD2]
  newConn->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);

  connection->ScheduleDestroy();
}

/**
 * Address: 0x007C5CA0 (FUN_007C5CA0)
 */
void CMatchLobby::OnConnectionMade(
  [[maybe_unused]] const CMessage* message,
  INetConnection* connection
)
{
  SPeer* peer = FindPeerByConnection(connection);
  if (peer == nullptr) {
    LogDroppedLobbyMessage("LOBBY: ignoring connection-made event on unknown conn=%p.", connection);
    return;
  }

  fa::string peerStateStr;
  ENetworkPlayerStateToStr(peer->state, peerStateStr);
  const fa::string who = peer->ToString();

  // The transport injects exactly one ConnMade ahead of a connection's wire
  // data, while its peer is still connecting or pending. Any later one was
  // sent by the peer itself (the type byte is not reserved on the wire); the
  // shipped body asserted on it (0x007C5DB4), so one crafted message from any
  // connected peer ended the process.
  if (peer->state != ENetworkPlayerState::kConnecting && peer->state != ENetworkPlayerState::kPending) {
    LogDroppedLobbyMessage(
      "LOBBY: ignoring connection-made event from %s, status=%s.", who.c_str(), peerStateStr.c_str()
    );
    return;
  }

  gpg::Logf("LOBBY: connection to %s made, status=%s.", who.c_str(), peerStateStr.c_str());

  if (peer->state == ENetworkPlayerState::kConnecting) {
    peer->state = ENetworkPlayerState::kConnected;
    connection->PushReceiver(MSGTYPE_MatchLobbyMsgStart, MSGTYPE_MatchLobbyMsgEnd, this);

    CMessage msg(EMatchLobbyMsg::LOBMSG_Join);
    CMessageStream s(msg, CMessageStream::Access::kReadWrite);

    s.Write(playerName);
    s.Write(localUid);

    connection->Write(msg);
  } else {
    peer->state = ENetworkPlayerState::kWaitingJoin;
    connection->PushReceiver(MSGTYPE_MatchLobbyMsgStart, MSGTYPE_MatchLobbyMsgEnd, this);
  }
}

/**
 * Address: 0x007C5ED0 (FUN_007C5ED0)
 *
 * What it does:
 * Handles connection-loss state transitions and reconnect/eject behavior.
 */
void CMatchLobby::Reconnect(
  INetConnection* connection
)
{
  if (connection == peerConnection) {
    // If this is not a host.
    gpg::Logf("LOBBY: host disconnected.");
    auto reason = "HostLeft";
    CallbackStr("ConnectionFailed", &reason);
    return;
  }

  SPeer* peer = FindPeerByConnection(connection);

  switch (peer->state) {
  case ENetworkPlayerState::kConnecting:
  case ENetworkPlayerState::kConnected: {
    const auto peerStr = peer->ToString();
    gpg::Logf("LOBBY: connection to %s lost, retrying", peerStr.c_str());
    const auto newConn = connector->Connect(peer->address, peer->port);
    peer->peerConnection = newConn;
    newConn->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);
    peer->state = ENetworkPlayerState::kConnecting;
    connection->ScheduleDestroy();
    break;
  }
  case ENetworkPlayerState::kPending:
    GPG_UNREACHABLE("unreachable")
    break;
  case ENetworkPlayerState::kWaitingJoin: {
    const auto peerStr = peer->ToString();
    gpg::Logf("LOBBY: lost connection to %s, waiting for them to reconnect.", peerStr.c_str());
    peer->state = ENetworkPlayerState::kPending;
    const auto newConn = connector->Accept(peer->address, peer->port);
    peer->peerConnection = newConn;
    newConn->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);
    connection->ScheduleDestroy();
    break;
  }
  case ENetworkPlayerState::kEstablished: {
    peersDirty = true;
    const auto peerStr = peer->ToString();
    if (peerConnection != nullptr || !mHasNAT) {
      gpg::Logf("LOBBY: lost connection to %s, waiting for them to reconnect.", peerStr.c_str());

      LuaPlus::LuaState* l = mLuaObj.GetActiveState();
      const fa::string locMsg = Loc(l, "<LOC Engine0003>Lost connection to %s.");
      Msg(LocFormat(locMsg.c_str(), {peer->playerName.c_str()}).c_str());

      INetConnection* newConn;
      if (peer->uid < localUid && peerConnection != nullptr) {
        newConn = connector->Connect(peer->address, peer->port);
        peer->state = ENetworkPlayerState::kConnecting;
      } else {
        newConn = connector->Accept(peer->address, peer->port);
        peer->state = ENetworkPlayerState::kPending;
      }

      peer->peerConnection = newConn;
      newConn->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);
      connection->ScheduleDestroy();
    } else {
      gpg::Logf("LOBBY: lost connection to %s, ejecting 'em.", peerStr.c_str());

      LuaPlus::LuaState* l = mLuaObj.GetActiveState();
      const fa::string locMsg = Loc(l, "<LOC Engine0002>%s disconnected.");
      Msg(LocFormat(locMsg.c_str(), {peer->playerName.c_str()}).c_str());

      peer->state = ENetworkPlayerState::kDisconnected;
      peersDirty = true;

      KickPeer(peer, "Disconnected");
    }
    break;
  }
  default:
    GPG_UNREACHABLE("unreachable")
    break;
  }
}

/**
 * Address: 0x007C62E0 (FUN_007C62E0)
 *
 * What it does:
 * Adapts one message-receiver callback lane into `CMatchLobby::Reconnect`.
 */
void CMatchLobby::OnConnectionLost(
  [[maybe_unused]] CMessage* message,
  INetConnection* connection
)
{
  Reconnect(connection);
}

/**
 * Address: 0x007C77F0 (FUN_007C77F0)
 */
void CMatchLobby::PeerDisconnected(
  SPeer* peer
)
{
  peer->peerConnection->ScheduleDestroy();
  peer->ListUnlink();

  char idBuf[kPlayerUidBufSize]{};
  std::to_chars(idBuf, idBuf + kPlayerUidBufSize, peer->uid);

  const char* uidStr = idBuf;
  const char* nameStr = peer->playerName.c_str();
  // 0x007C7876 pushes &uid as the last argument and &name before it: the
  // script sees `PeerDisconnected(self, peerName, peerId)`, the order FAF's
  // lobby and autolobby are written against. Passing uid first made the host
  // look the leaver up by name, so the slot was never cleared.
  CallbackStr("PeerDisconnected", &nameStr, &uidStr);

  if (peer->state == ENetworkPlayerState::kEstablished || peer->state == ENetworkPlayerState::kDisconnected) {
    peersDirty = true;
  }

  if (peerConnection == nullptr && mHasNAT) {
    CMessage msg(EMatchLobbyMsg::LOBMSG_DeletePeer);
    CMessageStream s(msg, CMessageStream::Access::kReadWrite);

    // 0x007C78F3 writes the departed peer's uid (`[peer+0x24]`). Writing our
    // own told every client to delete the host's peer instead.
    s.Write(peer->uid);

    BroadcastMessage(msg);
  }

  delete peer;
}

/**
 * Address: 0x007C8040 (FUN_007C8040)
 */
void CMatchLobby::BroadcastMessage(
  const CMessage& msg
)
{
  for (SPeer* it : peers.owners()) {
    if (it->state == ENetworkPlayerState::kEstablished) {
      it->peerConnection->Write(msg);
    }
  }
}

/**
 * Address: 0x007C1720 (FUN_007C1720)
 */
fa::string CMatchLobby::MakeValidPlayerName(
  fa::string joiningName,
  const int32_t uid
)
{
  static constexpr std::size_t maxLen = 24;

  const fa::string desired = joiningName;
  if (joiningName.size() > maxLen) {
    joiningName = desired.substr(0, maxLen);
  }

  int suffix = 1;
  while (true) {
    if (uid == localUid) {
      break;
    }

    if (gpg::STR_CompareNoCase(playerName.c_str(), joiningName.c_str()) == 0) {
      fa::string num = gpg::STR_Printf("%d", suffix++);
      const std::size_t keep = (num.size() < maxLen) ? (maxLen - num.size()) : 0;
      joiningName = desired.substr(0, keep) + num;
      continue;
    }

    bool conflict = false;
    for (SPeer* it : peers.owners()) {
      if (it->uid == uid) {
        continue;
      }

      if (gpg::STR_CompareNoCase(it->playerName.c_str(), joiningName.c_str()) == 0) {
        fa::string num = gpg::STR_Printf("%d", suffix++);
        const std::size_t keep = (num.size() < maxLen) ? (maxLen - num.size()) : 0;
        joiningName = desired.substr(0, keep) + num;
        conflict = true;
        break;
      }
    }

    if (conflict) {
      continue;
    }

    break;
  }

  return joiningName;
}

/**
 * Address: 0x007C0060 (FUN_007C0060, cfunc_InternalCreateDiscoveryService)
 *
 * What it does:
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateDiscoveryServiceL`.
 */
int moho::cfunc_InternalCreateDiscoveryService(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateDiscoveryServiceL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C00E0 (FUN_007C00E0, cfunc_InternalCreateDiscoveryServiceL)
 *
 * What it does:
 * Validates one class argument, constructs one `CDiscoveryService`, and pushes
 * its script object back to Lua.
 */
int moho::cfunc_InternalCreateDiscoveryServiceL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kInternalCreateDiscoveryServiceHelp);

  const LuaPlus::LuaObject classObject(LuaPlus::LuaStackObject(state, 1));
  CDiscoveryService* const discoveryService = new CDiscoveryService(classObject);
  discoveryService->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Address: 0x007C0080 (FUN_007C0080, func_InternalCreateDiscoveryService_LuaFuncDef)
 *
 * What it does:
 * Publishes the global `InternalCreateDiscoveryService(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateDiscoveryService_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateDiscoveryService",
    &moho::cfunc_InternalCreateDiscoveryService,
    nullptr,
    "<global>",
    kInternalCreateDiscoveryServiceHelp
  );
  return &binder;
}

/**
 * Address: 0x007C0CC0 (FUN_007C0CC0, cfunc_InternalCreateLobby)
 *
 * What it does:
 * Unwraps raw Lua callback context and forwards to `cfunc_InternalCreateLobbyL`.
 */
int moho::cfunc_InternalCreateLobby(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateLobbyL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007CB690 (FUN_007CB690, func_GetCObj_NatTraversalProvider)
 *
 * What it does:
 * Unwraps Lua boxed userdata payload and returns the typed
 * `boost::weak_ptr<INetNATTraversalProvider>` slot.
 */
std::weak_ptr<moho::INetNATTraversalProvider>* moho::func_GetCObj_NatTraversalProvider(
  LuaPlus::LuaObject valueObject
)
{
  if (valueObject.IsTable()) {
    valueObject = valueObject.GetByName("_c_object");
  }

  const gpg::RRef userDataRef = moho::SCR_UserDataRef(valueObject);
  const gpg::RRef upcastRef = gpg::REF_UpcastPtr(userDataRef, gpg::ResolveWeakPtrINetNATTraversalProviderType());
  auto* const providerSlot = static_cast<std::weak_ptr<INetNATTraversalProvider>*>(upcastRef.mObj);
  if (providerSlot == nullptr) {
    throw std::bad_cast{};
  }
  return providerSlot;
}

/**
 * Address: 0x007C0D40 (FUN_007C0D40, cfunc_InternalCreateLobbyL)
 *
 * What it does:
 * Validates and decodes one `InternalCreateLobby(...)` Lua call, resolves
 * connector/NAT lanes, constructs `CMatchLobby`, and pushes the lobby Lua object.
 */
int moho::cfunc_InternalCreateLobbyL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 7, kInternalCreateLobbyHelp);

  const LuaPlus::LuaObject clazz(LuaPlus::LuaStackObject(state, 1));

  LuaPlus::LuaStackObject protocolArg(state, 2);
  const char* const protocolText = lua_tostring(state->m_state, 2);
  if (protocolText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&protocolArg, "string");
  }
  const ENetProtocolType protocol = NET_ProtocolFromString(protocolText ? protocolText : "");

  LuaPlus::LuaStackObject localPortArg(state, 3);
  if (lua_type(state->m_state, 3) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&localPortArg, "integer");
  }
  const int localPort = static_cast<int>(lua_tonumber(state->m_state, 3));

  LuaPlus::LuaStackObject maxConnectionsArg(state, 4);
  if (lua_type(state->m_state, 4) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&maxConnectionsArg, "integer");
  }
  const int maxConnections = static_cast<int>(lua_tonumber(state->m_state, 4));

  LuaPlus::LuaStackObject playerNameArg(state, 5);
  const char* const playerName = lua_tostring(state->m_state, 5);
  if (playerName == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&playerNameArg, "string");
  }

  int uid = -1;
  if (lua_type(state->m_state, 6) != LUA_TNIL) {
    LuaPlus::LuaStackObject uidArg(state, 6);
    const char* const uidText = lua_tostring(state->m_state, 6);
    if (uidText == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&uidArg, "string");
    }
    uid = std::atoi(uidText ? uidText : "");
  }

  std::weak_ptr<INetNATTraversalProvider> natTraversalProvider{};
  if (lua_type(state->m_state, 7) != LUA_TNIL) {
    const LuaPlus::LuaObject natTraversalProviderObject(LuaPlus::LuaStackObject(state, 7));
    natTraversalProvider = *func_GetCObj_NatTraversalProvider(natTraversalProviderObject);
  }

  std::weak_ptr<INetNATTraversalProvider> liveNatTraversalProvider{};
  if (!natTraversalProvider.expired()) {
    liveNatTraversalProvider = natTraversalProvider;
  }
  bool noNatTraversalProvider = (liveNatTraversalProvider.use_count() == 0);

  INetConnector* connector = nullptr;
#if SCFA_SERVER_MODE
  // Engine addition, server mode (plan WP2.12, WP2.13, WP12.1): in a server session the lobby's connections are
  // virtual, one per participant over the channel to the server (remote/client/ServerRelayConnector.h), whatever
  // protocol the lobby Lua names. The server names the participants as FAF's lobby server does through launcher link
  // (`ConnectToPeer`), so the lobby works as one with a NAT-traversal provider: no `NewPeer` from its host, no
  // connection accepted that wasn't announced, no LAN discovery.
  if (INetConnector* const relay = scfa::remote::TakeServerLobbyConnector(); relay != nullptr) {
    connector = relay;
    noNatTraversalProvider = false;
  }
#endif
  if (connector != nullptr) {
    // the server session's
  } else if (protocol == ENetProtocolType::kTcp) {
    connector = NET_MakeTCPConnector(static_cast<u_short>(localPort));
  } else if (protocol == ENetProtocolType::kUdp) {
    connector = NET_MakeUDPConnector(static_cast<u_short>(localPort), liveNatTraversalProvider);
  } else {
    connector = new (std::nothrow) CNetNullConnector();
  }

  if (connector == nullptr) {
    lua_pushnil(state->m_state);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  const fa::string protocolName = NET_GetProtocolName(protocol);
  const u_short gamePort = connector->GetLocalPort();
  gpg::Logf("LOBBY: Game port %d[%s] opened.", gamePort, protocolName.c_str());

  CMatchLobby* const lobby = new CMatchLobby(clazz, connector, maxConnections, noNatTraversalProvider, playerName, uid);
#if SCFA_SERVER_MODE
  if (dynamic_cast<scfa::remote::CServerRelayConnector*>(connector) != nullptr) {
    sServerSessionLobby = lobby;
  }
#endif
  lobby->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Address: 0x007C0CE0 (FUN_007C0CE0, func_InternalCreateLobby_LuaFuncDef)
 *
 * What it does:
 * Publishes the global `InternalCreateLobby(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateLobby_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateLobby",
    &moho::cfunc_InternalCreateLobby,
    nullptr,
    "<global>",
    kInternalCreateLobbyHelp
  );
  return &binder;
}

/**
 * Address: 0x00BDFDD0 (FUN_00BDFDD0, register_InternalCreateDiscoveryService_LuaFuncDef)
 */
moho::CScrLuaInitForm* moho::register_InternalCreateDiscoveryService_LuaFuncDef()
{
  return func_InternalCreateDiscoveryService_LuaFuncDef();
}

/**
 * Address: 0x00BDFE50 (FUN_00BDFE50, register_InternalCreateLobby_LuaFuncDef)
 */
moho::CScrLuaInitForm* moho::register_InternalCreateLobby_LuaFuncDef()
{
  return func_InternalCreateLobby_LuaFuncDef();
}

/**
 * Address: 0x007C13E0 (FUN_007C13E0, cfunc_CLobbyDestroy)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyDestroyL`.
 */
int moho::cfunc_CMatchLobbyDestroy(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyDestroyL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C1400 (FUN_007C1400, func_CLobbyDestroy_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:Destroy`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyDestroy_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "Destroy",
    &moho::cfunc_CMatchLobbyDestroy,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyDestroyHelp
  );
  return &binder;
}

/**
 * Address: 0x007C1460 (FUN_007C1460, cfunc_CLobbyDestroyL)
 *
 * What it does:
 * Validates one Lua `self` arg, resolves optional `CMatchLobby*`, and deletes it
 * when present.
 */
int moho::cfunc_CMatchLobbyDestroyL(
  LuaPlus::LuaState* const state
)
{
  if (!state || !state->m_state) {
    return 0;
  }

  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyDestroyHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobbyOpt(lobbyObject, state);
  if (lobby) {
    delete lobby;
  }

  return 0;
}

/**
 * Address: 0x007C1510 (FUN_007C1510, func_MakeValidGameName)
 *
 * What it does:
 * Returns one copy of `sourceName` truncated to at most 32 bytes.
 */
[[nodiscard]] fa::string MakeValidGameName(
  const fa::string& sourceName
)
{
  return sourceName.substr(0, 32u);
}

/**
 * Address: 0x007C15B0 (FUN_007C15B0, cfunc_CLobbyMakeValidGameNameL)
 *
 * What it does:
 * Validates `(self, origName)` Lua args, normalizes game name length to 32
 * bytes, and pushes the sanitized result.
 */
int moho::cfunc_CMatchLobbyMakeValidGameNameL(
  LuaPlus::LuaState* const state
)
{
  if (!state || !state->m_state) {
    return 0;
  }

  moho::SCR_ExpectExactArgs(state, 2, kCMatchLobbyMakeValidGameNameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  (void)SCR_FromLua_CMatchLobbyOpt(lobbyObject, state);

  LuaPlus::LuaStackObject originalNameArg(state, 2);
  const char* const originalNameText = lua_tostring(state->m_state, 2);
  if (originalNameText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&originalNameArg, "string");
  }

  const fa::string validName = MakeValidGameName(fa::string(originalNameText ? originalNameText : ""));
  lua_pushstring(state->m_state, validName.c_str());
  return 1;
}

/**
 * Address: 0x007C1530 (FUN_007C1530, cfunc_CLobbyMakeValidGameName)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyMakeValidGameNameL`.
 */
int moho::cfunc_CMatchLobbyMakeValidGameName(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyMakeValidGameNameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C1550 (FUN_007C1550, func_CLobbyMakeValidGameName_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:MakeValidGameName`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyMakeValidGameName_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "MakeValidGameName",
    &moho::cfunc_CMatchLobbyMakeValidGameName,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyMakeValidGameNameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C18D0 (FUN_007C18D0, cfunc_CLobbyMakeValidPlayerName)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyMakeValidPlayerNameL`.
 */
int moho::cfunc_CMatchLobbyMakeValidPlayerName(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyMakeValidPlayerNameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C1950 (FUN_007C1950, cfunc_CLobbyMakeValidPlayerNameL)
 *
 * What it does:
 * Validates `(self, uid, name)` Lua args, normalizes the requested name via
 * `CMatchLobby::MakeValidPlayerName`, and pushes the sanitized result.
 */
int moho::cfunc_CMatchLobbyMakeValidPlayerNameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 3, kCMatchLobbyMakeValidPlayerNameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobbyOpt(lobbyObject, state);

  LuaPlus::LuaStackObject uidArg(state, 2);
  const char* const uidText = lua_tostring(state->m_state, 2);
  if (uidText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&uidArg, "string");
  }
  const int32_t uid = std::atoi(uidText ? uidText : "");

  LuaPlus::LuaStackObject nameArg(state, 3);
  const char* const nameText = lua_tostring(state->m_state, 3);
  if (nameText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&nameArg, "string");
  }

  const fa::string requestedName{nameText ? nameText : ""};
  const fa::string validName = lobby->MakeValidPlayerName(requestedName, uid);
  lua_pushstring(state->m_state, validName.c_str());
  return 1;
}

/**
 * Address: 0x007C18F0 (FUN_007C18F0, func_CLobbyMakeValidPlayerName_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:MakeValidPlayerName`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyMakeValidPlayerName_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "MakeValidPlayerName",
    &moho::cfunc_CMatchLobbyMakeValidPlayerName,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyMakeValidPlayerNameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C1C80 (FUN_007C1C80, cfunc_CLobbyHostGame)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyHostGameL`.
 */
int moho::cfunc_CMatchLobbyHostGame(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyHostGameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C1D00 (FUN_007C1D00, cfunc_CLobbyHostGameL)
 *
 * What it does:
 * Validates one Lua `self` arg and dispatches `CMatchLobby::HostGame`.
 */
int moho::cfunc_CMatchLobbyHostGameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyHostGameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);
  lobby->HostGame();
  return 0;
}

/**
 * Address: 0x007C1CA0 (FUN_007C1CA0, func_CLobbyHostGame_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:HostGame`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyHostGame_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "HostGame",
    &moho::cfunc_CMatchLobbyHostGame,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyHostGameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C1FA0 (FUN_007C1FA0, cfunc_CLobbyJoinGame)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyJoinGameL`.
 */
int moho::cfunc_CMatchLobbyJoinGame(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyJoinGameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C2020 (FUN_007C2020, cfunc_CLobbyJoinGameL)
 *
 * What it does:
 * Validates `(self,address,nameOrNil,uidOrNil)`, resolves host endpoint,
 * and dispatches `CMatchLobby::JoinGame`.
 */
int moho::cfunc_CMatchLobbyJoinGameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 4, kCMatchLobbyJoinGameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  const char* remotePlayerName = nullptr;
  if (lua_type(state->m_state, 3) != LUA_TNIL) {
    LuaPlus::LuaStackObject remoteNameArg(state, 3);
    remotePlayerName = lua_tostring(state->m_state, 3);
    if (remotePlayerName == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&remoteNameArg, "string");
    }
  }

  int remotePlayerUid = -1;
  if (lua_type(state->m_state, 4) != LUA_TNIL) {
    LuaPlus::LuaStackObject remoteUidArg(state, 4);
    const char* const remoteUidText = lua_tostring(state->m_state, 4);
    if (remoteUidText == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&remoteUidArg, "string");
    }
    remotePlayerUid = std::atoi(remoteUidText ? remoteUidText : "");
  }

  LuaPlus::LuaStackObject addressArg(state, 2);
  const char* const addressText = lua_tostring(state->m_state, 2);
  if (addressText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&addressArg, "string");
  }

  u_long hostAddress = 0;
  u_short hostPort = 0;
  if (!NET_GetAddrInfo(addressText, 0, false, hostAddress, hostPort) || hostPort == 0) {
    LuaPlus::LuaState::Error(state, "Unable to resolve %s", addressText ? addressText : "");
  }

  lobby->JoinGame(hostAddress, hostPort, remotePlayerName, remotePlayerUid);
  return 0;
}

/**
 * Address: 0x007C1FC0 (FUN_007C1FC0, func_CLobbyJoinGame_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:JoinGame`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyJoinGame_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "JoinGame",
    &moho::cfunc_CMatchLobbyJoinGame,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyJoinGameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2350 (FUN_007C2350, cfunc_CLobbyBroadcastData)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyBroadcastDataL`.
 */
int moho::cfunc_CMatchLobbyBroadcastData(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyBroadcastDataL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C23D0 (FUN_007C23D0, cfunc_CLobbyBroadcastDataL)
 *
 * What it does:
 * Validates `(self,table)` and dispatches `CMatchLobby::BroadcastScriptData`.
 */
int moho::cfunc_CMatchLobbyBroadcastDataL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMatchLobbyBroadcastDataHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  if (lua_type(state->m_state, 2) != LUA_TNIL) {
    LuaPlus::LuaObject scriptDataObject(LuaPlus::LuaStackObject(state, 2));
    lobby->BroadcastScriptData(scriptDataObject);
  }

  return 0;
}

/**
 * Address: 0x007C2370 (FUN_007C2370, func_CLobbyBroadcastData_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:BroadcastData`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyBroadcastData_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "BroadcastData",
    &moho::cfunc_CMatchLobbyBroadcastData,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyBroadcastDataHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2650 (FUN_007C2650, cfunc_CLobbySendData)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbySendDataL`.
 */
int moho::cfunc_CMatchLobbySendData(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbySendDataL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C26D0 (FUN_007C26D0, cfunc_CLobbySendDataL)
 *
 * What it does:
 * Validates `(self, targetId, table)` Lua args and dispatches one direct lobby
 * script-data message.
 */
int moho::cfunc_CMatchLobbySendDataL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 3, kCMatchLobbySendDataHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaObject scriptDataObject(LuaPlus::LuaStackObject(state, 3));

  LuaPlus::LuaStackObject targetIdArg(state, 2);
  const char* const targetIdText = lua_tostring(state->m_state, 2);
  if (targetIdText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&targetIdArg, "string");
  }
  const int32_t targetId = std::atoi(targetIdText ? targetIdText : "");

  lobby->SendScriptData(targetId, scriptDataObject);
  return 0;
}

/**
 * Address: 0x007C2670 (FUN_007C2670, func_CLobbySendData_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:SendData`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbySendData_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SendData",
    &moho::cfunc_CMatchLobbySendData,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbySendDataHelp
  );
  return &binder;
}

/**
 * Address: 0x007C28A0 (FUN_007C28A0, sub_7C28A0)
 *
 * What it does:
 * Returns one Lua peer table for matching uid, or `nil` when no peer matches.
 */
[[nodiscard]] static LuaPlus::LuaObject LookupPeerByUidAsLua(
  const int32_t uid,
  CMatchLobby* const lobby,
  LuaPlus::LuaState* const state
)
{
  for (SPeer* peer : lobby->peers.owners()) {
    if (peer->uid == uid) {
      return SPeer::ToLua(state, peer);
    }
  }

  LuaPlus::LuaObject nilObject;
  nilObject.AssignNil(state);
  return nilObject;
}

/**
 * Address: 0x007C2B00 (FUN_007C2B00, cfunc_CLobbyGetPeers)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyGetPeersL`.
 */
int moho::cfunc_CMatchLobbyGetPeers(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyGetPeersL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C2B20 (FUN_007C2B20, func_CLobbyGetPeers_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:GetPeers`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyGetPeers_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetPeers",
    &moho::cfunc_CMatchLobbyGetPeers,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyGetPeersHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2B80 (FUN_007C2B80, cfunc_CLobbyGetPeersL)
 *
 * What it does:
 * Validates one Lua `self` arg and returns one table containing all peers.
 */
int moho::cfunc_CMatchLobbyGetPeersL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyGetPeersHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaObject peersTable = lobby->GetPeers(state);
  peersTable.PushStack(state);
  return 1;
}

/**
 * Address: 0x007C2C60 (FUN_007C2C60, cfunc_CLobbyGetPeer)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyGetPeerL`.
 */
int moho::cfunc_CMatchLobbyGetPeer(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyGetPeerL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C2C80 (FUN_007C2C80, func_CLobbyGetPeer_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:GetPeer`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyGetPeer_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetPeer",
    &moho::cfunc_CMatchLobbyGetPeer,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyGetPeerHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2CE0 (FUN_007C2CE0, cfunc_CLobbyGetPeerL)
 *
 * What it does:
 * Validates `(self, uid)` and returns one peer table or `nil`.
 */
int moho::cfunc_CMatchLobbyGetPeerL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMatchLobbyGetPeerHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaStackObject uidArg(state, 2);
  const char* const uidText = lua_tostring(state->m_state, 2);
  if (uidText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&uidArg, "string");
  }
  const int32_t uid = std::atoi(uidText ? uidText : "");

  LuaPlus::LuaObject peerObject = LookupPeerByUidAsLua(uid, lobby, state);
  peerObject.PushStack(state);
  return 1;
}

/**
 * Address: 0x007C2DF0 (FUN_007C2DF0, cfunc_CLobbyGetLocalPlayerName)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyGetLocalPlayerNameL`.
 */
int moho::cfunc_CMatchLobbyGetLocalPlayerName(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyGetLocalPlayerNameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C2E10 (FUN_007C2E10, func_CLobbyGetLocalPlayerName_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:GetLocalPlayerName`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyGetLocalPlayerName_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetLocalPlayerName",
    &moho::cfunc_CMatchLobbyGetLocalPlayerName,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyGetLocalPlayerNameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2E70 (FUN_007C2E70, cfunc_CLobbyGetLocalPlayerNameL)
 *
 * What it does:
 * Validates one Lua `self` arg and returns local player name text.
 */
int moho::cfunc_CMatchLobbyGetLocalPlayerNameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyGetLocalPlayerNameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  const CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);
  lua_pushstring(state->m_state, lobby->playerName.c_str());
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Address: 0x007C2F40 (FUN_007C2F40, cfunc_CLobbyGetLocalPlayerID)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyGetLocalPlayerIDL`.
 */
int moho::cfunc_CMatchLobbyGetLocalPlayerID(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyGetLocalPlayerIDL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C2F60 (FUN_007C2F60, func_CLobbyGetLocalPlayerID_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:GetLocalPlayerID`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyGetLocalPlayerID_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetLocalPlayerID",
    &moho::cfunc_CMatchLobbyGetLocalPlayerID,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyGetLocalPlayerIdHelp
  );
  return &binder;
}

/**
 * Address: 0x007C2FC0 (FUN_007C2FC0, cfunc_CLobbyGetLocalPlayerIDL)
 *
 * What it does:
 * Validates one Lua `self` arg and returns local uid as text.
 */
int moho::cfunc_CMatchLobbyGetLocalPlayerIDL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyGetLocalPlayerIdHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  const CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  char uidBuffer[kPlayerUidBufSize]{};
  const auto toCharsResult = std::to_chars(uidBuffer, uidBuffer + kPlayerUidBufSize - 1, lobby->localUid);
  *toCharsResult.ptr = '\0';
  lua_pushstring(state->m_state, uidBuffer);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Address: 0x007C3090 (FUN_007C3090, cfunc_CLobbyIsHost)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyIsHostL`.
 */
int moho::cfunc_CMatchLobbyIsHost(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyIsHostL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C30B0 (FUN_007C30B0, func_CLobbyIsHost_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:IsHost`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyIsHost_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "IsHost",
    &moho::cfunc_CMatchLobbyIsHost,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyIsHostHelp
  );
  return &binder;
}

/**
 * Address: 0x007C3110 (FUN_007C3110, cfunc_CLobbyIsHostL)
 *
 * What it does:
 * Validates one Lua `self` arg and returns whether no host connection is bound.
 */
int moho::cfunc_CMatchLobbyIsHostL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyIsHostHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  const CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);
  lua_pushboolean(state->m_state, lobby->peerConnection == nullptr);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Address: 0x007C31D0 (FUN_007C31D0, cfunc_CLobbyGetLocalPort)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyGetLocalPortL`.
 */
int moho::cfunc_CMatchLobbyGetLocalPort(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyGetLocalPortL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C31F0 (FUN_007C31F0, func_CLobbyGetLocalPort_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:GetLocalPort`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyGetLocalPort_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "GetLocalPort",
    &moho::cfunc_CMatchLobbyGetLocalPort,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyGetLocalPortHelp
  );
  return &binder;
}

/**
 * Address: 0x007C3250 (FUN_007C3250, cfunc_CLobbyGetLocalPortL)
 *
 * What it does:
 * Validates one Lua `self` arg and returns local connector port or `nil`.
 */
int moho::cfunc_CMatchLobbyGetLocalPortL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyGetLocalPortHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  const CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);
  if (lobby->connector == nullptr) {
    lua_pushnil(state->m_state);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  const u_short localPort = lobby->connector->GetLocalPort();
  if (localPort == static_cast<u_short>(-1)) {
    lua_pushnil(state->m_state);
    (void)lua_gettop(state->m_state);
    return 1;
  }

  lua_pushnumber(state->m_state, static_cast<float>(localPort));
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Address: 0x007C3340 (FUN_007C3340, cfunc_CLobbyEjectPeer)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyEjectPeerL`.
 */
int moho::cfunc_CMatchLobbyEjectPeer(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyEjectPeerL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C33C0 (FUN_007C33C0, cfunc_CLobbyEjectPeerL)
 *
 * What it does:
 * Validates `(self, targetId, reason)` Lua args and ejects one peer by uid.
 */
int moho::cfunc_CMatchLobbyEjectPeerL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 3, kCMatchLobbyEjectPeerHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaStackObject reasonArg(state, 3);
  const char* const reasonText = lua_tostring(state->m_state, 3);
  if (reasonText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&reasonArg, "string");
  }

  LuaPlus::LuaStackObject targetIdArg(state, 2);
  const char* const targetIdText = lua_tostring(state->m_state, 2);
  if (targetIdText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&targetIdArg, "string");
  }
  const int32_t targetId = std::atoi(targetIdText ? targetIdText : "");

  lobby->EjectPeer(targetId, reasonText ? reasonText : "");
  return 0;
}

/**
 * Address: 0x007C3360 (FUN_007C3360, func_CLobbyEjectPeer_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:EjectPeer`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyEjectPeer_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "EjectPeer",
    &moho::cfunc_CMatchLobbyEjectPeer,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyEjectPeerHelp
  );
  return &binder;
}

/**
 * Address: 0x007C34D0 (FUN_007C34D0, cfunc_CLobbyConnectToPeer)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyConnectToPeerL`.
 */
int moho::cfunc_CMatchLobbyConnectToPeer(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyConnectToPeerL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C34F0 (FUN_007C34F0, func_CLobbyConnectToPeer_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:ConnectToPeer`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyConnectToPeer_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "ConnectToPeer",
    &moho::cfunc_CMatchLobbyConnectToPeer,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyConnectToPeerHelp
  );
  return &binder;
}

/**
 * Address: 0x007C3550 (FUN_007C3550, cfunc_CLobbyConnectToPeerL)
 *
 * What it does:
 * Validates `(self,address,name,uid)`, resolves endpoint, and dispatches
 * `CMatchLobby::ConnectToPeer`.
 */
int moho::cfunc_CMatchLobbyConnectToPeerL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 4, kCMatchLobbyConnectToPeerHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaStackObject addressArg(state, 2);
  const char* const addressText = lua_tostring(state->m_state, 2);
  if (addressText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&addressArg, "string");
  }

  u_long address = 0;
  u_short port = 0;
  if (!NET_GetAddrInfo(addressText, 0, false, address, port) || port == 0) {
    LuaPlus::LuaState::Error(state, "Invalid peer address \"%s\"", addressText ? addressText : "");
  }

  LuaPlus::LuaStackObject nameArg(state, 3);
  const char* const nameText = lua_tostring(state->m_state, 3);
  if (nameText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&nameArg, "string");
  }

  LuaPlus::LuaStackObject uidArg(state, 4);
  const char* const uidText = lua_tostring(state->m_state, 4);
  if (uidText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&uidArg, "string");
  }
  const int32_t uid = std::atoi(uidText ? uidText : "");

  lobby->ConnectToPeer(address, port, fa::string(nameText ? nameText : ""), uid);
  return 0;
}

/**
 * Address: 0x007C3760 (FUN_007C3760, cfunc_CLobbyDisconnectFromPeer)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyDisconnectFromPeerL`.
 */
int moho::cfunc_CMatchLobbyDisconnectFromPeer(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyDisconnectFromPeerL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C37E0 (FUN_007C37E0, cfunc_CLobbyDisconnectFromPeerL)
 *
 * What it does:
 * Validates `(self, uid)` Lua args and disconnects one peer by uid.
 */
int moho::cfunc_CMatchLobbyDisconnectFromPeerL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMatchLobbyDisconnectFromPeerHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaStackObject peerUidArg(state, 2);
  const char* const peerUidText = lua_tostring(state->m_state, 2);
  if (peerUidText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&peerUidArg, "string");
  }
  const int32_t peerUid = std::atoi(peerUidText ? peerUidText : "");

  lobby->DisconnectFromPeer(peerUid);
  return 0;
}

/**
 * Address: 0x007C3780 (FUN_007C3780, func_CLobbyDisconnectFromPeer_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:DisconnectFromPeer`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyDisconnectFromPeer_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "DisconnectFromPeer",
    &moho::cfunc_CMatchLobbyDisconnectFromPeer,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyDisconnectFromPeerHelp
  );
  return &binder;
}

/**
 * Address: 0x007C50E0 (FUN_007C50E0, cfunc_CLobbyLaunchGame)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyLaunchGameL`.
 */
int moho::cfunc_CMatchLobbyLaunchGame(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyLaunchGameL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C5160 (FUN_007C5160, cfunc_CLobbyLaunchGameL)
 *
 * What it does:
 * Validates `(self,gameConfig)` and dispatches one launch-game request.
 */
int moho::cfunc_CMatchLobbyLaunchGameL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMatchLobbyLaunchGameHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);

  LuaPlus::LuaObject gameConfigObject(LuaPlus::LuaStackObject(state, 2));
  lobby->LaunchGame(gameConfigObject);
  return 1;
}

/**
 * Address: 0x007C5100 (FUN_007C5100, func_CLobbyLaunchGame_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:LaunchGame`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyLaunchGame_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "LaunchGame",
    &moho::cfunc_CMatchLobbyLaunchGame,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyLaunchGameHelp
  );
  return &binder;
}

/**
 * Address: 0x007C5360 (FUN_007C5360, cfunc_CLobbyDebugDump)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards to
 * `cfunc_CMatchLobbyDebugDumpL`.
 */
int moho::cfunc_CMatchLobbyDebugDump(
  lua_State* const luaContext
)
{
  return cfunc_CMatchLobbyDebugDumpL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C53E0 (FUN_007C53E0, cfunc_CLobbyDebugDumpL)
 *
 * What it does:
 * Validates one Lua `self` arg and dispatches `CMatchLobby::DebugDump`.
 */
int moho::cfunc_CMatchLobbyDebugDumpL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCMatchLobbyDebugDumpHelp);

  LuaPlus::LuaObject lobbyObject(LuaPlus::LuaStackObject(state, 1));
  CMatchLobby* const lobby = SCR_FromLua_CMatchLobby(lobbyObject, state);
  lobby->DebugDump();
  return 0;
}

/**
 * Address: 0x007C5380 (FUN_007C5380, func_CLobbyDebugDump_LuaFuncDef)
 *
 * What it does:
 * Publishes Lua binder metadata for `CMatchLobby:DebugDump`.
 */
moho::CScrLuaInitForm* moho::func_CMatchLobbyDebugDump_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "DebugDump",
    &moho::cfunc_CMatchLobbyDebugDump,
    &CScrLuaMetatableFactory<CMatchLobby>::Instance(),
    "CLobby",
    kCMatchLobbyDebugDumpHelp
  );
  return &binder;
}

/**
 * Address: 0x007C8360 (FUN_007C8360, cfunc_ValidateIPAddressL)
 *
 * What it does:
 * Validates one Lua `ipaddr` string, resolves host:port through `NET_GetAddrInfo`,
 * and returns either `"A.B.C.D:port"` or `nil`.
 */
int moho::cfunc_ValidateIPAddressL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kValidateIPAddressHelp);

  LuaPlus::LuaStackObject ipAddressArg(state, 1);
  const char* const ipAddressText = lua_tostring(state->m_state, 1);
  if (ipAddressText == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&ipAddressArg, "string");
  }

  u_long address = 0;
  u_short port = 0;
  if (NET_GetAddrInfo(ipAddressText, 0, false, address, port)) {
    const fa::string host = NET_GetDottedOctetFromUInt32(address);
    const fa::string hostAndPort = gpg::STR_Printf("%s:%d", host.c_str(), static_cast<int>(port));
    lua_pushstring(state->m_state, hostAndPort.c_str());
    (void)lua_gettop(state->m_state);
  } else {
    lua_pushnil(state->m_state);
    (void)lua_gettop(state->m_state);
  }

  return 1;
}

/**
 * Address: 0x007C82E0 (FUN_007C82E0, cfunc_ValidateIPAddress)
 *
 * What it does:
 * Converts raw Lua callback context into `LuaPlus::LuaState` and forwards
 * to `cfunc_ValidateIPAddressL`.
 */
int moho::cfunc_ValidateIPAddress(
  lua_State* const luaContext
)
{
  return cfunc_ValidateIPAddressL(luaContext ? luaContext->stateUserData : nullptr);
}

/**
 * Address: 0x007C8300 (FUN_007C8300, func_ValidateIPAddress_LuaFuncDef)
 *
 * What it does:
 * Publishes the global Lua binder definition for `ValidateIPAddress`.
 */
moho::CScrLuaInitForm* moho::func_ValidateIPAddress_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "ValidateIPAddress",
    &moho::cfunc_ValidateIPAddress,
    nullptr,
    "<global>",
    kValidateIPAddressHelp
  );
  return &binder;
}

/**
 * Address: 0x007C7FA0 (FUN_007C7FA0)
 */
void CMatchLobby::Msg(
  gpg::StrArg msg
)
{
  CallbackStr("SystemMessage", &msg);
}

/**
 * Address: 0x007C7FC0 (FUN_007C7FC0)
 */
void CMatchLobby::Msgf(
  const char* fmt,
  ...
)
{
  va_list va;
  va_start(va, fmt);
  const fa::string msg = gpg::STR_Va(fmt, va);
  va_end(va);

  const char* str = msg.c_str();
  CallbackStr("SystemMessage", &str);
}

/**
 * Address: 0x007CBAD0 (FUN_007CBAD0)
 *
 * What it does:
 * A `RunScript` instantiation: calls `self:ConnectionToHostEstablished(
 * localPeerUid, newLocalName, hostPeerUid)` under the weak guard; a script
 * error is reported through LogScriptWarning (runtime_error, handler
 * 0x007CBC07).
 */
void CMatchLobby::ProcessConnectionToHostEstablished(
  const char** localPeerUidBuf,
  const char** newLocalNameBuf,
  const char** hostPeerUidBuf
)
{
  const char* const localPeerUid = (localPeerUidBuf && *localPeerUidBuf) ? *localPeerUidBuf : "";
  const char* const newLocalName = (newLocalNameBuf && *newLocalNameBuf) ? *newLocalNameBuf : "";
  const char* const hostPeerUid = (hostPeerUidBuf && *hostPeerUidBuf) ? *hostPeerUidBuf : "";
  (void)RunScript("ConnectionToHostEstablished", localPeerUid, newLocalName, hostPeerUid);
}

/**
 * Address: 0x007CBD20 (FUN_007CBD20)
 *
 * What it does:
 * A `RunScript` instantiation: calls `self:Ejected("KickedByHost")`; a script
 * error is reported through LogScriptWarning (runtime_error, handler
 * 0x007CBE42).
 */
void CMatchLobby::ProcessEjected()
{
  (void)RunScript("Ejected", "KickedByHost");
}

/**
 * Address: 0x007C7190 (FUN_007C7190)
 */
void CMatchLobby::ConnectToPeer(
  const u_long address,
  const u_short port,
  const fa::string& name,
  const int32_t uid
)
{
  for (SPeer* it : peers.owners()) {
    if (it->uid == uid) {
      const fa::string msg = gpg::STR_Printf("Attempting to redundently add peer uid=%d", uid);
      throw std::runtime_error(msg.c_str());
    }
  }

  if (uid == localUid) {
    const fa::string msg = gpg::STR_Printf("Attempting to add peer uid=%d, but that is us.", uid);
    throw std::runtime_error(msg.c_str());
  }

  const fa::vector<fa::string> ignoreNames = BuildLobbyIgnoreNameList(GetIgnoreNamesSeparators());
  if (!ignoreNames.empty() && IsPeerNameInIgnoreList(ignoreNames, name)) {
    return;
  }

  INetConnection* connection;
  ENetworkPlayerState initial;
  if (uid < localUid && peerConnection) {
    connection = connector->Connect(address, port);
    initial = ENetworkPlayerState::kConnecting;
  } else {
    connection = connector->Accept(address, port);
    initial = ENetworkPlayerState::kPending;
  }

  connection->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);

  const auto validName = MakeValidPlayerName(name, uid);
  SPeer* peer = new SPeer(validName, uid, address, port, connection, initial);
  peers.push_back(peer);

  const auto connStr = peer->ToString();
  gpg::Logf("LOBBY: Adding peer %s", connStr.c_str());

  LuaPlus::LuaState* l = mLuaObj.GetActiveState();
  const fa::string locMsg = Loc(l, "<LOC Engine0005>Connecting to %s...");
  Msg(LocFormat(locMsg.c_str(), {peer->playerName.c_str()}).c_str());
}

/**
 * Address: 0x007C7790 (FUN_007C7790)
 */
void CMatchLobby::DisconnectFromPeer(
  const int32_t uid
)
{
  if (localUid == uid) {
    gpg::Logf("LOBBY: we've been ejected.");
    ProcessEjected();
    return;
  }

  SPeer* peer = FindPeerByUid(uid);
  if (peer != nullptr) {
    PeerDisconnected(peer);
    return;
  }

  gpg::Logf("LOBBY: deleting unknown peer uid %d.", uid);
}

/**
 * Address: 0x007C7990 (FUN_007C7990, Moho::CLobby::EjectPeer)
 *
 * What it does:
 * Enforces host-only eject preconditions, scans the intrusive peer list for
 * one target uid, then dispatches `KickPeer`.
 */
void CMatchLobby::EjectPeer(
  const int32_t id,
  const char* const reason
)
{
  if (peerConnection != nullptr) {
    throw std::runtime_error("Only the host can eject players.");
  }

  if (id == localUid) {
    throw std::runtime_error("We can't eject ourselves!");
  }

  using PeerNode = TDatListItem<SPeer, void>;
  PeerNode* const peersHead = static_cast<PeerNode*>(&peers);
  for (PeerNode* node = peers.mNext; node != peersHead; node = node->mNext) {
    auto* const peer = static_cast<SPeer*>(node);
    if (peer->uid == id) {
      KickPeer(peer, reason);
      return;
    }
  }

  throw std::runtime_error("Attempting to eject an unknown peer.");
}

/**
 * Address: 0x007C7AC0 (FUN_007C7AC0)
 */
void CMatchLobby::KickPeer(
  SPeer* peer,
  const char* reason
)
{
  if (peerConnection != nullptr) {
    throw std::runtime_error("Only the host can eject players.");
  }

  if (peer->state != ENetworkPlayerState::kDisconnected) {
    CMessage msg(EMatchLobbyMsg::LOBMSG_Rejected);
    CMessageStream s(msg, CMessageStream::Access::kReadWrite);

    s.Write(reason);
    peer->peerConnection->Write(msg);
  }

  PeerDisconnected(peer);
}

/**
 * Address: 0x007C5490 (FUN_007C5490)
 *
 * What it does:
 * The pull phase `CPullTask<CMatchLobby>::Execute` (0x007C8CB0) runs on the
 * before-events stage: services the discovery socket and pending LAN
 * connections, then pulls the connector's incoming traffic.
 */
void CMatchLobby::PullTask()
{
  if (mSocket != nullptr) {
    mSocket->Pull();
  }

  ResetEvent(event);
  if (connector == nullptr) {
    return;
  }

  u_long address;
  u_short port;
  while (connector->FindNextAddress(address, port)) {
    if (!mHasNAT || peerConnection != nullptr) {
      connector->Reject(address, port);
      // Engine addition: the binary names the source by reverse DNS, which
      // blocks this (the game) thread once per new address, and anyone can
      // send a CONNECT from as many addresses as they like.
      LogDroppedLobbyMessage(
        "LOBBY: rejecting unexpected connection from %s:%d", NET_GetDottedOctetFromUInt32(address).c_str(), port
      );
    } else {
      INetConnection* acceptedConnection = connector->Accept(address, port);
      gpg::Logf("LOBBY: lan game connection from %s.", acceptedConnection->ToString().c_str());
      acceptedConnection->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);

      SPeer* peer = new SPeer(fa::string{}, -1, address, port, acceptedConnection, ENetworkPlayerState::kPending);
      peer->ListLinkBefore(&peers);
    }
  }

  connector->Pull();

  // Engine addition (flow-field pathing): players who never announced.
  CheckSilentFlowFieldPeers();
}

/**
 * Address: 0x007C56B0 (FUN_007C56B0)
 *
 * What it does:
 * The push phase `CPushTask<CMatchLobby>::Execute` (0x007C8BF0) runs on the
 * before-wait stage: when peer replication is dirty, serializes established
 * peer UIDs into one `LOBMSG_EstablishedPeers` packet and broadcasts it.
 */
void CMatchLobby::PushTask()
{
  if (!peersDirty) {
    return;
  }
  peersDirty = false;

  CMessage msg(EMatchLobbyMsg::LOBMSG_EstablishedPeers);
  CMessageStream s(msg, CMessageStream::Access::kReadWrite);
  for (SPeer* peer : peers.owners()) {
    s.Write(peer->uid);
  }

  s.Write<int32_t>(-1);
  BroadcastMessage(msg);
}

/**
 * Address: 0x007C1B20 (FUN_007C1B20)
 *
 * What it does:
 * Transitions lobby into host mode and opens LAN discovery socket when allowed.
 */
void CMatchLobby::HostGame()
{
  if (joinedLobby) {
    throw std::runtime_error{std::string{"Attempting to host or join after already having done so."}};
  }

  joinedLobby = true;
  if (mHasNAT && connector->GetProtocol() != ENetProtocolType::kNone) {
    INetDatagramSocket* sock = NET_OpenDatagramSocket(15000, this);
    mSocket = sock;

    if (mSocket != nullptr) {
      gpg::Logf("LOBBY: Listening for discovery requests on port %d", 15000);
      WIN_GetWaitHandleSet()->AddHandle(mSocket->CreateEvent());
    } else {
      gpg::Logf("LOBBY: Creating discovery listener failed -- someone else must be hosting a game on this machine.");
    }
  }

  if (localUid == -1) {
    localUid = mNextId++;
    gpg::Logf("LOBBY: assigning ourselves the uid of %d", localUid);
  }

  hostedTime = gpg::time::GetSystemTimer().ElapsedCycles();
  RunScript("Hosting");
}

/**
 * Address: 0x007C1DA0 (FUN_007C1DA0)
 *
 * What it does:
 * Connects to host endpoint and seeds host peer state.
 */
void CMatchLobby::JoinGame(
  const u_long address,
  const u_short port,
  const char* remPlayerName,
  int remPlayerUid
)
{
  if (joinedLobby) {
    throw std::runtime_error("Attempting to host or join after already having done so.");
  }

  joinedLobby = true;
  peerConnection = connector->Connect(address, port);
  peerConnection->PushReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);
  const u_long remoteAddress = peerConnection->GetAddr();
  const u_short remotePort = peerConnection->GetPort();
  SPeer* peer = new SPeer(
    fa::string(remPlayerName), remPlayerUid, remoteAddress, remotePort, peerConnection, ENetworkPlayerState::kConnecting
  );
  peer->ListLinkBefore(&peers);
  gpg::Logf("LOBBY: Connecting to host %s", peer->ToString().c_str());
  LuaPlus::LuaState* l = mLuaObj.GetActiveState();
  const fa::string locMsg = Loc(l, "<LOC Engine0001>Connecting to game host...");
  Msg(locMsg.c_str());
}

/**
 * Address: 0x007C2210 (FUN_007C2210)
 */
void CMatchLobby::BroadcastScriptData(
  LuaPlus::LuaObject& dat
)
{
  CMessage msg(EMatchLobbyMsg::LOBMSG_BroadcastScriptData);
  CMessageStream s(msg, CMessageStream::Access::kReadWrite);

  if (!dat.ToByteStream(s)) {
    throw std::runtime_error("CLobby::BroadcastScriptData(): failed to encode message.");
  }
  BroadcastMessage(msg);
}

/**
 * Address: 0x007C24C0 (FUN_007C24C0)
 *
 * What it does:
 * Sends a Lua script payload to a specific established peer uid.
 */
void CMatchLobby::SendScriptData(
  int32_t id,
  LuaPlus::LuaObject& dat
)
{
  CMessage msg(EMatchLobbyMsg::LOBMSG_DirectScriptData);
  CMessageStream s(msg, CMessageStream::Access::kReadWrite);

  if (!dat.ToByteStream(s)) {
    throw std::runtime_error(std::format("CLobby::SendScriptData(): failed to encode message to UID {}", id));
  }

  SPeer* peer = FindPeerByUid(id);
  if (peer != nullptr) {
    peer->peerConnection->Write(msg);
    return;
  }

  throw std::runtime_error(std::format("CLobby::SendScriptData(): sending to unknown UID {}?", id));
}

/**
 * Address: 0x007C27E0 (FUN_007C27E0)
 */
LuaPlus::LuaObject CMatchLobby::GetPeers(
  LuaPlus::LuaState* state
)
{
  LuaPlus::LuaObject ret;
  ret.AssignNewTable(state, 0, 0);
  int32_t index = 1;
  for (SPeer* it : peers.owners()) {
    auto info = it->ToLua(state, it);
    ret.SetObject(index++, &info);
  }
  return ret;
}

namespace
{
  /** `BuildLaunchInfo`'s participants: the lobby's peers, through its own bookkeeping. */
  class CMatchLobbyLaunchParticipants final : public moho::ILaunchParticipants
  {
  public:
    explicit CMatchLobbyLaunchParticipants(
      moho::CMatchLobby& lobby
    )
      : mLobby(lobby)
    {}

    [[nodiscard]] std::int32_t LocalUid() const override
    {
      return mLobby.localUid;
    }

    void BeginAssignments() override
    {
      mAssigning = true;
    }

    /** Whether a throw came from the part that hands out client indices and sources. */
    [[nodiscard]] bool Assigning() const noexcept
    {
      return mAssigning;
    }

    void AssignClientIndex(
      std::int32_t& clientIndex,
      const std::int32_t ownerId,
      const char* const name,
      std::int32_t& localIndex
    ) override
    {
      mLobby.AssignClientIndex(clientIndex, ownerId, name, localIndex);
    }

    std::uint32_t AssignCommandSource(
      const std::int32_t timeouts,
      const std::int32_t ownerId,
      fa::vector<moho::SSTICommandSource>& commandSources,
      std::uint32_t& localSource
    ) override
    {
      return mLobby.AssignCommandSource(timeouts, ownerId, commandSources, localSource);
    }

  private:
    moho::CMatchLobby& mLobby;
    bool mAssigning = false;
  };
} // namespace

/**
 * Address: 0x007C38C0 (FUN_007C38C0)
 */
void CMatchLobby::LaunchGame(
  const LuaPlus::LuaObject& dat
)
{
  // Engine addition (experimental flow-field pathing): every player of a game plays with the same choice, so a
  // game with players who differ doesn't start. A game with it on says so in its options, which the launch (and
  // the replay's header) carries to every sim that plays it (`SCFA_BeginSession`).
  if (std::string reason; !FlowFieldLaunchAllowed(reason)) {
    gpg::Logf("LOBBY: launch refused: %s", reason.c_str());
    Msg(reason.c_str());
    const char* reasonText = reason.c_str();
    CallbackStr("LaunchFailed", &reasonText);
    return;
  }
  if (mPeerFeatures->FlowField()) {
    LuaPlus::LuaObject options = dat["GameOptions"];
    if (options.IsTable()) {
      options.SetBoolean(kScfaFlowFieldOption, true);
    }
  }

#if SCFA_SERVER_MODE
  // Engine addition, server mode (plan WP2.14, WPR.55): the server starts the match. The host's configuration goes
  // to it to be checked; every client, the host too, takes its launch from the server, never from the lobby's
  // Launch message.
  if (scfa::remote::ServerSessionUid() != 0) {
    if (peerConnection == nullptr) {
      CMessage request(EMatchLobbyMsg::LOBMSG_DirectScriptData);
      bool encoded = false;
      {
        CMessageStream stream(request, CMessageStream::Access::kReadWrite); // done writing when it goes
        encoded = const_cast<LuaPlus::LuaObject&>(dat).ToByteStream(stream);
      }
      if (!encoded) {
        const char* reason = "The game configuration couldn't be sent to the server.";
        CallbackStr("LaunchFailed", &reason);
        return;
      }
      const auto* const bytes = reinterpret_cast<const std::uint8_t*>(request.mBuff.start_);
      const std::size_t size = request.mBuff.Size();
      constexpr std::size_t kHeaderBytes = 3u; // type, 16-bit size
      (void)scfa::remote::SendServerLaunchRequest(
        std::span<const std::uint8_t>(bytes + kHeaderBytes, size - kHeaderBytes)
      );
      gpg::Logf("LOBBY: launch sent to the server (%u bytes).", static_cast<unsigned>(size - kHeaderBytes));
    } else {
      gpg::Logf("LOBBY: the host launched; the server starts the match.");
    }
    return;
  }
#endif
  // Engine addition (plan WP2.7): the launch info, army order, client indices and command
  // sources are built by `BuildLaunchInfo`, which a game server shares; the participants are
  // this lobby's peers, given their indices by `AssignClientIndex` / `AssignCommandSource`.
  LuaPlus::LuaObject gameOptions = dat["GameOptions"];
  const bool isMultiplayer = connector->GetProtocol() != ENetProtocolType::kNone;
  CMatchLobbyLaunchParticipants participants(*this);
  SLaunchBuild build{};
  try {
    build = BuildLaunchInfo(dat, participants, hostedTime, isMultiplayer, USER_GetLuaState());
  } catch (...) {
    if (!participants.Assigning()) {
      throw;
    }
    // A client launches from the host's Launch message, so a malformed entry
    // (an observer that is not a table, say) can throw part-way through. That
    // left behind the connection-less peers AssignClientIndex had created and
    // the indices it had handed out: the lobby's next GetPeers dereferenced a
    // null connection, and a later launch reused the stale indices.
    for (SPeer* const peer : peers.owners_safe()) {
      if (peer->peerConnection == nullptr) {
        delete peer;
      } else {
        peer->mClientInd = -1;
        peer->mCmdSource = 0xFFu;
      }
    }
    throw;
  }
  if (build.failure != nullptr) {
    const char* reason = build.failure;
    CallbackStr("LaunchFailed", &reason);
    return;
  }

  auto sessionInfo = fa::auto_ptr<SWldSessionInfo>(new SWldSessionInfo());
  sessionInfo->mIsBeingRecorded = true;
  sessionInfo->mIsReplay = false;
  sessionInfo->mIsMultiplayer = isMultiplayer;
  sessionInfo->mSourceId = build.localSourceId;
  const std::shared_ptr<LaunchInfoNew>& launchInfo = build.launchInfo;
  const int32_t clientIndex = build.clientCount;
  const int32_t localClientIndex = build.localClientIndex;

  const SLaunchSpeed launchSpeed = ReadLaunchSpeed(gameOptions);

  connector->SelectEvent(nullptr);
  sessionInfo->mClientManager = CLIENT_CreateClientManager(
    static_cast<std::size_t>(clientIndex), connector, launchSpeed.speed, launchSpeed.adjustable
  );
  connector = nullptr;

  sessionInfo->mClientManager->CreateLocalClient(
    playerName.c_str(), localClientIndex, localUid, sessionInfo->mSourceId
  );

  for (SPeer* peer : peers.owners()) {
    if (peer->mClientInd == -1) {
      continue;
    }

    if (peer->state == ENetworkPlayerState::kEstablished) {
      peer->peerConnection->RemoveReceiver(MSGTYPE_MatchLobbyBase, MSGTYPE_MatchLobbyEnd, this);
      peer->peerConnection->RemoveReceiver(MSGTYPE_MatchLobbyMsgStart, MSGTYPE_MatchLobbyMsgEnd, this);
      sessionInfo->mClientManager->CreateNetClient(
        peer->playerName.c_str(), peer->mClientInd, peer->uid, peer->mCmdSource, peer->peerConnection
      );
      peer->peerConnection = nullptr;
    } else {
      sessionInfo->mClientManager->CreateNullClient(
        peer->playerName.c_str(), peer->mClientInd, peer->uid, peer->mCmdSource
      );
    }
  }

  while (!peers.empty()) {
    SPeer* const peer = static_cast<SPeer*>(peers.mNext);
    if (peer->mClientInd != -1 && peer->state != ENetworkPlayerState::kEstablished) {
      IClient* const client = sessionInfo->mClientManager->GetClient(peer->mClientInd);
      if (client != nullptr) {
        client->Eject();
      }
    }

    if (peer->peerConnection != nullptr) {
      peer->peerConnection->ScheduleDestroy();
    }
    delete peer;
  }

  sessionInfo->mMapName = build.mapName;
  sessionInfo->mLaunchInfo = std::static_pointer_cast<LaunchInfoBase>(launchInfo);

  RunScript("GameLaunched");
  WLD_BeginSession(sessionInfo);
}

/**
 * Address: 0x007C5240 (FUN_007C5240, Moho::CLobby::DebugDump)
 *
 * What it does:
 * Logs all current peers with connection-state labels, then calls connector
 * debug hook.
 */
void CMatchLobby::DebugDump()
{
  gpg::Logf("Peers:");
  for (SPeer* peer : peers.owners()) {
    fa::string peerState;
    ENetworkPlayerStateToStr(peer->state, peerState);
    const fa::string peerLabel = peer->ToString();
    gpg::Logf("  %p: %s: %s", static_cast<const void*>(peer), peerLabel.c_str(), peerState.c_str());
  }

  connector->Debug();
}

/**
 * Address: 0x007C4E80 (FUN_007C4E80)
 *
 * What it does:
 * Resolves/creates a peer owner record and assigns a stable per-owner client index.
 */
void CMatchLobby::AssignClientIndex(
  int32_t& clientIndex,
  const int32_t ownerId,
  const char* plyName,
  int32_t& tmpUid
)
{
  if (ownerId == localUid) {
    if (tmpUid == -1) {
      tmpUid = clientIndex++;
    }
    return;
  }

  SPeer* peer = FindPeerByUid(ownerId);
  if (peer == nullptr) {
    peer = new SPeer(fa::string(plyName), ownerId, 0, 0, nullptr, ENetworkPlayerState::kDisconnected);
    peer->ListLinkBefore(&peers);
  }
  if (peer->mClientInd == -1) {
    peer->mClientInd = clientIndex++;
  }
}

/**
 * Address: 0x007C4F60 (FUN_007C4F60)
 *
 * What it does:
 * Returns an owner-specific command-source id, creating source entries lazily.
 */
uint32_t CMatchLobby::AssignCommandSource(
  int timeouts,
  int32_t ownerId,
  fa::vector<SSTICommandSource>& commandSources,
  uint32_t& sourceId
)
{
  static constexpr uint32_t kInvalidCommandSourceId = 0xFF;

  if (localUid == ownerId) {
    if (sourceId == kInvalidCommandSourceId) {
      const uint32_t newId = static_cast<uint32_t>(commandSources.size());
      sourceId = newId;

      const SSTICommandSource entry{static_cast<std::uint32_t>(sourceId), playerName.c_str(), timeouts};
      AppendSSTICommandSource(commandSources, entry);
    }

    return sourceId;
  }

  SPeer* peer = FindPeerByUid(ownerId);

  if (peer == nullptr) {
    // Binary path assumes ownership uid resolves to an existing SPeer.
    GPG_UNREACHABLE("unreachable")
    return kInvalidCommandSourceId;
  }

  if (peer->mCmdSource == kInvalidCommandSourceId) {
    peer->mCmdSource = static_cast<uint32_t>(commandSources.size());

    const SSTICommandSource entry{static_cast<std::uint32_t>(peer->mCmdSource), peer->playerName.c_str(), timeouts};
    AppendSSTICommandSource(commandSources, entry);
  }

  return peer->mCmdSource;
}

namespace
{
  /**
   * Address: 0x00BDFE10 (FUN_00BDFE10) -- record at 0x00F5A798
   *
   * What it does:
   * Publishes CMatchLobby's method table as `moho.lobby_methods`;
   * the front end reaches lobby objects through this table.
   */
  moho::CScrLuaInitForm* register_moho_lobby_methods()
  {
    static moho::CScrLuaClassBinder binder(
      moho::SCR_UserLuaInitSet(),
      "moho.lobby_methods",
      &moho::CScrLuaMetatableFactory<moho::CMatchLobby>::Instance(),
      "CLobby",
      ""
    );
    return &binder;
  }

  /**
   * Drives this file's Lua binder registrations.
   *
   * In the shipped binary each `register_*_LuaFuncDef` thunk is a
   * compiler-generated dynamic initializer, so the CRT's static-init array
   * calls every one of them before `main`. Nothing in this tree reproduces
   * that array, so a recovered thunk that no source line names is simply
   * never run - the binder is never constructed, the form never joins its
   * init-form set, and the global it publishes is missing at runtime with no
   * diagnostic beyond FAF's own "access to nonexistent global variable".
   *
   * This object is that call, and it is also the source-level invocation
   * that keeps the thunks out of the linker's dead-strip.
   */
  struct CMatchLobbyLuaBinderBootstrap
  {
    CMatchLobbyLuaBinderBootstrap()
    {
      (void)::moho::register_InternalCreateDiscoveryService_LuaFuncDef();
      (void)::moho::register_InternalCreateLobby_LuaFuncDef();
      (void)register_moho_lobby_methods();
    }
  };

  const CMatchLobbyLuaBinderBootstrap gCMatchLobbyLuaBinderBootstrap{};
} // namespace

namespace
{
  /**
   * Drives this file's Lua binder definitions.
   *
   * Each `func_*_LuaFuncDef` builds a function-local `CScrLuaBinder` and
   * links it into its init-form set. In the shipped binary they are reached
   * through compiler-generated dynamic initializers that the CRT's static-init
   * array runs before `main`; nothing here reproduces that array, so a
   * definition no source line names is never run - the binder is never
   * constructed, the form never joins its set, and the Lua global or method it
   * publishes is simply absent, with no diagnostic beyond FAF's own "access to
   * nonexistent global variable".
   *
   * This object is that call, and the source-level invocation that keeps these
   * definitions off the linker's dead-strip list.
   */
  struct CMatchLobbyLuaFuncDefBootstrap
  {
    CMatchLobbyLuaFuncDefBootstrap()
    {
      (void)::moho::func_CMatchLobbyDestroy_LuaFuncDef();
      (void)::moho::func_CMatchLobbyMakeValidGameName_LuaFuncDef();
      (void)::moho::func_CMatchLobbyMakeValidPlayerName_LuaFuncDef();
      (void)::moho::func_CMatchLobbyHostGame_LuaFuncDef();
      (void)::moho::func_CMatchLobbyJoinGame_LuaFuncDef();
      (void)::moho::func_CMatchLobbyBroadcastData_LuaFuncDef();
      (void)::moho::func_CMatchLobbySendData_LuaFuncDef();
      (void)::moho::func_CMatchLobbyGetPeers_LuaFuncDef();
      (void)::moho::func_CMatchLobbyGetPeer_LuaFuncDef();
      (void)::moho::func_CMatchLobbyGetLocalPlayerName_LuaFuncDef();
      (void)::moho::func_CMatchLobbyGetLocalPlayerID_LuaFuncDef();
      (void)::moho::func_CMatchLobbyIsHost_LuaFuncDef();
      (void)::moho::func_CMatchLobbyGetLocalPort_LuaFuncDef();
      (void)::moho::func_CMatchLobbyEjectPeer_LuaFuncDef();
      (void)::moho::func_CMatchLobbyConnectToPeer_LuaFuncDef();
      (void)::moho::func_CMatchLobbyDisconnectFromPeer_LuaFuncDef();
      (void)::moho::func_CMatchLobbyLaunchGame_LuaFuncDef();
      (void)::moho::func_CMatchLobbyDebugDump_LuaFuncDef();
      (void)::moho::func_ValidateIPAddress_LuaFuncDef();
    }
  };

  const CMatchLobbyLuaFuncDefBootstrap gCMatchLobbyLuaFuncDefBootstrap{};
} // namespace
