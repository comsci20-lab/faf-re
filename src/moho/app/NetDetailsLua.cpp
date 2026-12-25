// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (Remastered UI look, Connectivity window): the UI Lua's view of how this game's
// players are linked: whether the game runs on a server or between the players, whether this game runs its peer
// links itself or a launcher's ICE adapter does, each link's numbers as the F11 network panel shows them, and which
// players announced links of their own (EPeerFeature::NativeLinks). Also the net graph's numbers (net_Graph,
// Shift+F11): the lockstep driver's beats in hand and waits, or a server game's view buffer, lanes and own-unit
// prediction.

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>

#include "lua/LuaObject.h"
#include "moho/app/NetworkPanel.h"
#include "moho/console/CConCommand.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/net/CClientManagerImpl.h"
#include "moho/net/IClient.h"
#include "moho/net/NetlinkPeers.h"
#include "moho/net/PeerFeatures.h"
#include "moho/sim/CWldSession.h"
#include "moho/sim/ISTIDriver.h"
#include "moho/sim/SimDriver.h"
#include "remote/client/ServerConnect.h"
#include "remote/client/ServerLaneMeter.h"

namespace moho
{
  int net_Graph = 0;

  void NETGRAPH_Step()
  {
    net_Graph = (std::clamp(net_Graph, 0, 3) + 1) % 4;
  }
} // namespace moho

namespace
{
  moho::TConVar<int> gTConVar_net_Graph(
    "net_Graph",
    "The net graph over the game, at the lower right: 0 (default) off, 1 a line and a strip of beats, 2 frame, beat "
    "and "
    "ping lanes, 3 every player's link or the server's lanes too. Shift+F11 steps through them.",
    &moho::net_Graph
  );

  void SetString(
    lua_State* const L,
    const char* const key,
    const std::string& value
  )
  {
    lua_pushstring(L, key);
    lua_pushstring(L, value.c_str());
    lua_settable(L, -3);
  }

  void SetNumber(
    lua_State* const L,
    const char* const key,
    const double value
  )
  {
    lua_pushstring(L, key);
    lua_pushnumber(L, static_cast<lua_Number>(value));
    lua_settable(L, -3);
  }

  void SetBoolean(
    lua_State* const L,
    const char* const key,
    const bool value
  )
  {
    lua_pushstring(L, key);
    lua_pushboolean(L, value ? 1 : 0);
    lua_settable(L, -3);
  }

  /** The lane a link's game traffic takes, as the F11 panel names it. */
  const char* LaneName(
    const moho::SNetlinkPeerInfo& p
  )
  {
    if (p.gameChannel) {
      return p.gameChannelEncrypted ? "encrypted" : "plain";
    }
    if (p.onLane) {
      return p.laneEncrypted ? "encrypted" : "plain";
    }
    return "off";
  }

  /** table = ScfaNet_Links(): { mode = 'server'|'peer', links = 'native'|'adapter', peers = { {id, login, state,
   *  connected, path, localType, remoteType, rtt, lane, sent, resends, copies, received, lost, loss}, ... },
   *  announced = { [client] = bool }, native = { [client] = bool } } (clients 1-based, as GetSessionClients). */
  int LinksBody(
    lua_State* const L
  )
  {
    const moho::SNetlinkSnapshot view = moho::NETLINK_GetSnapshot();
    const bool server = scfa::remote::client::CServerLaneMeter::Get().Snapshot().active;
    lua_newtable(L);
    SetString(L, "mode", server ? "server" : "peer");
    SetString(L, "links", view.mode.empty() ? "adapter" : "native");

    lua_pushstring(L, "peers");
    lua_newtable(L);
    int row = 1;
    for (const moho::SNetlinkPeerInfo& p : view.peers) {
      lua_pushnumber(L, static_cast<lua_Number>(row++));
      lua_newtable(L);
      SetString(L, "id", std::to_string(p.id));
      SetString(L, "login", p.login);
      SetString(L, "state", p.state);
      SetBoolean(L, "connected", p.connected);
      const bool relayed = p.localType == "relay" || p.remoteType == "relay";
      SetString(L, "path", !p.connected || p.localType.empty() ? "" : relayed ? "relayed" : "direct");
      SetString(L, "pathText", moho::NETPANEL_PathText(p));
      SetNumber(L, "rtt", p.rttMs);
      SetString(L, "lane", LaneName(p));
      SetNumber(L, "sent", static_cast<double>(p.sent));
      SetNumber(L, "resends", static_cast<double>(p.resends));
      SetNumber(L, "copies", static_cast<double>(p.copies));
      SetNumber(L, "received", static_cast<double>(p.received));
      SetNumber(L, "lost", static_cast<double>(p.lost));
      SetNumber(L, "loss", p.received > 0 ? p.lossPercent : -1.0);
      lua_settable(L, -3);
    }
    lua_settable(L, -3);

    lua_pushstring(L, "announced");
    lua_newtable(L);
    lua_pushstring(L, "native");
    lua_newtable(L);
    if (moho::ISTIDriver* const driver = moho::WLD_GetDriver()) {
      if (moho::CClientManagerImpl* const manager = driver->GetClientManager()) {
        std::scoped_lock lock(manager->mLock);
        const moho::IClient* const local = manager->GetLocalClient();
        const int count = static_cast<int>(manager->NumberOfClients());
        for (int i = 0; i < count; ++i) {
          const moho::IClient* const client = manager->GetClient(i);
          if (client == nullptr) {
            continue;
          }
          const bool own = client == local;
          const bool announced = own || (manager->mPeerFeatures && manager->mPeerFeatures->PeerAnnounced(i));
          const bool native = own
            ? moho::NATIVENET_Enabled()
            : manager->mPeerFeatures && manager->mPeerFeatures->PeerSupports(i, moho::EPeerFeature::NativeLinks);
          lua_pushnumber(L, static_cast<lua_Number>(i + 1));
          lua_pushboolean(L, native ? 1 : 0);
          lua_settable(L, -3); // native
          lua_pushnumber(L, static_cast<lua_Number>(i + 1));
          lua_pushboolean(L, announced ? 1 : 0);
          lua_settable(L, -5); // announced
        }
      }
    }
    lua_settable(L, -5); // native into the result
    lua_settable(L, -3); // announced into the result
    return 1;
  }

  int Binding(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    return state != nullptr && state->m_state != nullptr ? LinksBody(state->m_state) : 0;
  }

  void SetCount(
    lua_State* const L,
    const char* const key,
    const std::uint64_t value
  )
  {
    SetNumber(L, key, static_cast<double>(value));
  }

  /** The lockstep driver's sample (peer to peer, or a game against the AI) into the table on top. */
  void PeerGraph(
    lua_State* const L,
    moho::CSimDriver& driver
  )
  {
    moho::CSimDriver::SNetGraphSample sample;
    driver.TakeNetGraphSample(sample);
    SetString(L, "mode", "peer");
    SetNumber(L, "beat", sample.mBeat);
    SetNumber(L, "pending", sample.mPending);
    SetNumber(L, "ready", sample.mReady);
    SetNumber(L, "queued", sample.mQueued);
    SetNumber(L, "simStepMs", sample.mSimStepMs);
    SetNumber(L, "topSpeed", sample.mTopSpeed);
    SetNumber(L, "wantedSpeed", sample.mWantedSpeed);
    SetNumber(L, "realSpeed", sample.mRealSpeed);
    static constexpr const char* kWaits[4] = {"none", "readiness", "data", "ack"};
    SetString(L, "wait", kWaits[std::clamp(sample.mWaitKind, 0, 3)]);
    SetNumber(L, "waitBeat", sample.mWaitBeat);
    lua_pushstring(L, "waitFor");
    lua_newtable(L);
    int at = 1;
    for (const int client : sample.mWaitFor) {
      lua_pushnumber(L, static_cast<lua_Number>(at++));
      lua_pushnumber(L, static_cast<lua_Number>(client + 1));
      lua_settable(L, -3);
    }
    lua_settable(L, -3);
    SetNumber(L, "localClient", sample.mLocalClient + 1);
    lua_pushstring(L, "clients");
    lua_newtable(L);
    at = 1;
    for (const moho::CSimDriver::SNetGraphPeer& peer : sample.mPeers) {
      lua_pushnumber(L, static_cast<lua_Number>(at++));
      lua_newtable(L);
      SetNumber(L, "client", peer.mClient + 1);
      SetString(L, "name", peer.mName);
      SetBoolean(L, "ejecting", peer.mEjecting);
      SetNumber(L, "ping", peer.mPingMs);
      SetNumber(L, "maxSpeed", peer.mMaxSpeed);
      SetNumber(L, "data", peer.mData);
      SetNumber(L, "behind", peer.mBehind);
      SetNumber(L, "avail", peer.mAvail);
      lua_settable(L, -3);
    }
    lua_settable(L, -3);
  }

  /** A server game's view buffer, bytes by lane and own-unit prediction into the table on top. */
  void ServerGraph(
    lua_State* const L,
    const scfa::remote::client::SServerLaneSnapshot& lanes
  )
  {
    SetString(L, "mode", "server");
    SetCount(L, "views", lanes.views);
#if SCFA_SERVER_MODE // the server session is built only in server mode
    if (const std::optional<scfa::remote::SServerLinkView> link = scfa::remote::ServerSessionLinkView()) {
      lua_pushstring(L, "link");
      lua_newtable(L);
      SetNumber(L, "rtt", link->rttMs);
      SetNumber(L, "rttMin", link->rttMinMs);
      SetNumber(L, "loss", link->lossPercent);
      SetNumber(L, "reconnects", link->reconnects);
      SetBoolean(L, "queueing", link->queueing);
      lua_settable(L, -3);
    }
#endif
    lua_pushstring(L, "lanes");
    lua_newtable(L);
    for (std::size_t lane = 0; lane < scfa::remote::client::kServerLaneCount; ++lane) {
      lua_pushnumber(L, static_cast<lua_Number>(lane + 1));
      lua_newtable(L);
      SetString(L, "name", scfa::remote::client::ServerLaneName(static_cast<scfa::remote::client::EServerLane>(lane)));
      SetCount(L, "total", lanes.total[lane]);
      SetNumber(L, "perSecond", lanes.perSecond[lane]);
      lua_settable(L, -3);
    }
    lua_settable(L, -3);
    const scfa::remote::client::SServerInterpSnapshot& b = lanes.interp;
    lua_pushstring(L, "buffer");
    lua_newtable(L);
    SetBoolean(L, "on", b.on);
    SetBoolean(L, "adaptive", b.adaptive);
    SetNumber(L, "target", b.target);
    SetNumber(L, "depth", b.depth);
    SetNumber(L, "late95Ms", b.lateness95Ms);
    SetCount(L, "late", b.lateViews);
    SetCount(L, "missing", b.underruns);
    SetCount(L, "madeUp", b.synthesized);
    SetCount(L, "stalls", b.stalls);
    SetNumber(L, "stallSeconds", b.stallSeconds);
    SetCount(L, "catchUps", b.catchUps);
    lua_settable(L, -3);
    const scfa::remote::client::SServerPredictSnapshot& p = lanes.predict;
    lua_pushstring(L, "predict");
    lua_newtable(L);
    SetBoolean(L, "on", p.on);
    SetCount(L, "commands", p.commands);
    SetCount(L, "moves", p.moveCommands);
    SetCount(L, "answered", p.answered);
    SetCount(L, "refused", p.refused);
    SetCount(L, "corrections", p.corrections);
    SetCount(L, "snaps", p.snaps);
    SetNumber(L, "correctionSum", p.correctionSum);
    SetNumber(L, "correctionMost", p.correctionMost);
    SetCount(L, "shown", p.displayed);
    SetCount(L, "led", p.ledDisplayed);
    SetCount(L, "past", p.predictedDisplayed);
    lua_settable(L, -3);
  }

  /** table = ScfaNet_Graph(): { level = net_Graph, mode = 'peer'|'server'|'none', ... } (see PeerGraph, ServerGraph);
   *  ScfaNet_Graph(true): { level } alone, what the graph asks while it is off. */
  int GraphBody(
    lua_State* const L
  )
  {
    const bool levelOnly = lua_toboolean(L, 1) != 0;
    lua_newtable(L);
    SetNumber(L, "level", std::clamp(moho::net_Graph, 0, 3));
    if (levelOnly) {
      return 1;
    }
    const scfa::remote::client::SServerLaneSnapshot lanes = scfa::remote::client::CServerLaneMeter::Get().Snapshot();
    if (lanes.active) {
      ServerGraph(L, lanes);
    } else if (auto* const driver = dynamic_cast<moho::CSimDriver*>(moho::WLD_GetDriver())) {
      PeerGraph(L, *driver);
    } else {
      SetString(L, "mode", "none");
    }
    return 1;
  }

  int GraphBinding(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    return state != nullptr && state->m_state != nullptr ? GraphBody(state->m_state) : 0;
  }

  struct NetDetailsLuaBootstrap
  {
    NetDetailsLuaBootstrap()
    {
      static moho::CScrLuaBinder links(
        moho::SCR_UserLuaInitSet(),
        "ScfaNet_Links",
        &Binding,
        nullptr,
        "<global>",
        "table ScfaNet_Links() - how this game's players are linked: the session's mode, who runs the links, and each "
        "link's numbers."
      );
      static moho::CScrLuaBinder graph(
        moho::SCR_UserLuaInitSet(),
        "ScfaNet_Graph",
        &GraphBinding,
        nullptr,
        "<global>",
        "table ScfaNet_Graph() - the net graph's numbers now: net_Graph's level, and the lockstep driver's beats and "
        "waits or a server game's view buffer, lanes and prediction."
      );
    }
  };

  NetDetailsLuaBootstrap gNetDetailsLuaBootstrap;
} // namespace
