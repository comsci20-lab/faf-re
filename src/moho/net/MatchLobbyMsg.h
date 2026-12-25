// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdint>

namespace moho
{
  /**
   * NOTE: Real enum name came
   */
  enum class EMatchLobbyMsg : uint8_t
  {
    /**
     * Data payload:
     *  - fa::string - player name
     *  - int32_t       - requested UUID
     *
     * Referenced in:
     * - moho::CMatchLobby::ConnectionMade
     */
    LOBMSG_Join = 100,

    /**
     * Data payload:
     *  - fa::string - reason
     *
     * Referenced in:
     * - moho::CMatchLobby::PeerJoined
     */
    LOBMSG_Rejected = 101,

    /**
     * Data payload:
     *  - fa::string - host display name
     *  - int32_t       - host UUID
     *  - int32_t       - assigned player UUID
     *  - fa::string - rename self to (new player name)
     *  - int32_t       - unknown (4 bytes)
     *
     * References:
     * - moho::CMatchLobby::PeerJoined
     */
    LOBMSG_Welcome = 102,

    /**
     * Data payload:
     *  - string  - peer name
     *  - u_long  - address
     *  - u_short - port
     *  - int32_t - UUID
     *
     * References:
     */
    LOBMSG_NewPeer = 103,

    /**
     * Data payload:
     *  - int32_t - UUID
     *
     * References:
     * - moho::CMatchLobby::PeerDisconnected
     */
    LOBMSG_DeletePeer = 104,

    /**
     * Data payload:
     *  - int32_t[X] - UUID
     *  - int32_t    - -1 (array end marker)
     *
     * References:
     * - moho::CMatchLobby::PullTask
     */
    LOBMSG_EstablishedPeers = 105,

    /**
     *  - Used to broadcast script data to everyone.
     *
     * References:
     * - moho::CMatchLobby::BroadcastScriptData
     *
     * Data payload:
     *  - LuaObject - Script object
     */
    LOBMSG_BroadcastScriptData = 106,

    /**
     *  - Used to send script data to direct peer(s).
     *
     * References:
     * - moho::CMatchLobby::SendScriptData
     *
     * Data payload:
     *  - LuaObject - Script object
     */
    LOBMSG_DirectScriptData = 107,

    /**
     *  - Lobby related, broadcast to UDP/15000.
     *
     * References:
     *
     * Data payload: <nothing>
     */
    LOBMSG_DiscoveryRequest = 110,

    /**
     *  - Lobby related, broadcast to UDP/15000.
     *
     * References:
     *
     * Data payload: <nothing>
     */
    LOBMSG_DiscoveryResponse = 111,

    /**
     * Added in our engine implementation: the peer announcement while in the
     * lobby, and its feature traffic (docs/modding/PEER_FEATURES.md, LobbyPeerFeatures.h).
     *
     * Data payload: kind byte, then as that kind says.
     */
    LOBMSG_PeerFeatures = 112,

    /**
     * Exclusive upper bound for lobby-message receiver range.
     * Not emitted as a normal lobby payload message.
     */
    LOBMSG_LobbyMsgEnd = 120,
    LOBMSG_HandshakeLast = LOBMSG_LobbyMsgEnd,

    /**
     * Data payload: <nothing>
     */
    LOBMSG_ConnFailed = 200,

    /**
     * Data payload: <nothing>
     */
    LOBMSG_ConnMade = 201,

    /**
     * Data payload: <nothing>
     */
    LOBMSG_ConnLostErrored = 202,

    /**
     * Data payload: <nothing>
     */
    LOBMSG_ConnLostEof = 203,

    LOBMSG_Unknown0 = 204,
    LOBMSG_Unknown1 = 205,
    LOBMSG_Unknown2 = 206,
    LOBMSG_Unknown3 = 207,
    LOBMSG_Unknown4 = 208,
    LOBMSG_Unknown5 = 209,

    /**
     * Exclusive upper bound for connection-event receiver range.
     * Not observed as an emitted message id in audited FA/Moho paths.
     */
    LOBMSG_ConnMsgEnd = 210,
    LOBMSG_Unknown6 = LOBMSG_ConnMsgEnd,
  };
} // namespace moho
