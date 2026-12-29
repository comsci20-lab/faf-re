// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Robustness tests for the code that parses what other players send: the Lua
// byte-stream decoder, message framing, the command-stream decoder, client
// control messages and the lobby. Each test feeds malformed input straight to
// the engine's own functions and checks that it is refused cleanly (nothing
// escapes, nothing reaches the sink, the Lua stack is left as it was), and that
// the matching well-formed input still goes through.
//
// Build: cmake --build --preset clang-x64-release --target scfa_net_tests
// Run:   build\clang-x64-release\tests\scfa_net_tests.exe   (exit code = failures)

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <limits>
#include <memory>
#include <new>
#include <random>
#include <span>
#include <string>
#include <iterator>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "scfa/core/algorithms/MD5.h"
#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/MemBufferStream.h"
#include "scfa/core/streams/PipeStream.h"
#include "lua/LuaObject.h"
#include "lua/LuaParser.h"
#include "lua/LuaPrimitives.h"
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/sim/CVFSImpl.h"
#include "moho/sim/FafGameVersion.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/command/ICommandSink.h"
#include "moho/command/SSTITarget.h"
#include "moho/console/CConCommand.h"
#include "moho/misc/CDecoder.h"
#include "moho/misc/SessionStartup.h"
#include "moho/net/CClientManagerImpl.h"
#include "moho/net/NetworkWaitTracker.h"
#include "moho/net/NetworkWaitWriter.h"
#include "moho/net/MatchLobby.h"
#include "moho/net/CMessage.h"
#include "moho/net/CNetClient.h"
#include "moho/net/CRejoinFeed.h"
#include "moho/net/CReplayClient.h"
#include "moho/net/PeerFeatures.h"
#include "moho/net/EClientMsg.h"
#include "moho/net/ECmdStreamOp.h"
#include "moho/net/MatchLobbyMsg.h"
#include "scfa/core/algorithms/SHA256.h"
#include "moho/net/CommandStreamCheck.h"
#include "moho/net/IClientMgrUIInterface.h"
#include "moho/net/NetConVars.h"
#include "moho/net/PeerFeatures.h"
#include "moho/net/INetConnection.h"
#include "moho/net/INetConnector.h"
#include "moho/net/SPeer.h"
#include "moho/render/camera/VTransform.h"
#include "moho/sim/SOCellPos.h"
#include "moho/sim/WldSessionInfo.h"
#if SCFA_SERVER_MODE
#include "remote/client/ServerConnect.h"
#include "remote/net/GameLinks.h"
#include "remote/net/RoomSignals.h"
#endif

using namespace moho;

namespace
{
  // --- Harness ---------------------------------------------------------------------------

  // --- Byte building -----------------------------------------------------------------------

  struct Bytes
  {
    std::string data;

    template <class T>
    Bytes& Put(
      const T& value
    )
    {
      data.append(reinterpret_cast<const char*>(&value), sizeof(value));
      return *this;
    }
    Bytes& U8(
      std::uint8_t v
    )
    {
      return Put(v);
    }
    Bytes& I32(
      std::int32_t v
    )
    {
      return Put(v);
    }
    Bytes& U32(
      std::uint32_t v
    )
    {
      return Put(v);
    }
    Bytes& F32(
      float v
    )
    {
      return Put(v);
    }
    Bytes& Str(
      const char* s
    )
    {
      data.append(s, std::strlen(s) + 1);
      return *this;
    }
    Bytes& Raw(
      const std::string& s
    )
    {
      data += s;
      return *this;
    }
  };

  // SCR byte-stream values (LuaObject::ToByteStream's tags).
  std::string LuaNumber(
    const float v
  )
  {
    return Bytes{}.U8(0).F32(v).data;
  }
  std::string LuaString(
    const char* s
  )
  {
    return Bytes{}.U8(1).Str(s).data;
  }
  std::string LuaNil()
  {
    return std::string(1, '\x02');
  }
  std::string LuaTable(
    const std::string& entries
  )
  {
    return "\x04" + entries + "\x05";
  }

  // `depth` tables, each the value of key "k" in the one around it.
  std::string LuaNested(
    const int depth
  )
  {
    std::string out;
    for (int i = 1; i < depth; ++i) {
      out += "\x04" + LuaString("k");
    }
    out += "\x04\x05";
    out.append(static_cast<std::size_t>(depth - 1), '\x05');
    return out;
  }

  template <class E>
  CMessage MakeMessage(
    const E type,
    const std::string& payload
  )
  {
    CMessage msg(type);
    if (!payload.empty()) {
      msg.Append(payload.data(), payload.size());
    }
    return msg;
  }

  // --- Lua decoding ------------------------------------------------------------------------

  LuaPlus::LuaState& TestLuaState()
  {
    static LuaPlus::LuaState state(LuaPlus::LuaState::LIB_BASE);
    return state;
  }

  enum class DecodeMode
  {
    Network,
    Local
  };

  // Decodes `bytes`; returns whether it succeeded. Checks the Lua stack is left
  // as it was either way.
  bool Decode(
    const std::string& bytes,
    LuaPlus::LuaObject& out,
    const DecodeMode mode = DecodeMode::Network
  )
  {
    LuaPlus::LuaState& state = TestLuaState();
    const int top = lua_gettop(state.GetCState());

    const scfa::MemBuffer<const char> buffer = scfa::CopyMemBuffer(bytes.data(), bytes.size());
    scfa::MemBufferStream stream(buffer);
    scfa::BinaryReader reader(&stream);

    bool decoded = true;
    try {
      if (mode == DecodeMode::Network) {
        out.SCR_FromByteStream(out, &state, &reader);
      } else {
        out.SCR_FromLocalByteStream(out, &state, &reader);
      }
    } catch (const std::exception&) {
      decoded = false;
    }

    EXPECT_EQ(lua_gettop(state.GetCState()), top);
    return decoded;
  }

  bool DecodeFails(
    const std::string& bytes
  )
  {
    LuaPlus::LuaObject out;
    return !Decode(bytes, out);
  }

  void TestLuaValidValues()
  {
    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(LuaNumber(2.5f), out) && out.IsNumber() && out.GetNumber() == 2.5);
    EXPECT_TRUE(Decode(LuaString("hello"), out) && out.IsString() && std::strcmp(out.GetString(), "hello") == 0);

    const std::string table = LuaTable(LuaString("Type") + LuaString("Chat") + LuaNumber(1.0f) + LuaNumber(7.0f));
    EXPECT_TRUE(Decode(table, out) && out.IsTable());
    EXPECT_TRUE(out["Type"].IsString() && std::strcmp(out["Type"].GetString(), "Chat") == 0);
    EXPECT_TRUE(out[1].IsNumber() && out[1].GetNumber() == 7.0);

    // Top-level nil, stray end tag and unknown tag decode to nil.
    EXPECT_TRUE(Decode(LuaNil(), out) && out.IsNil());
    EXPECT_TRUE(Decode(std::string(1, '\x05'), out) && out.IsNil());
    EXPECT_TRUE(Decode(std::string(1, '\x09'), out) && out.IsNil());
  }

  // Follows key "k" `steps` times.
  LuaPlus::LuaObject Descend(
    LuaPlus::LuaObject table,
    const int steps
  )
  {
    for (int i = 0; i < steps && table.IsTable(); ++i) {
      table = table["k"];
    }
    return table;
  }

  void TestLuaNestingLimit()
  {
    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(LuaNested(256), out) && out.IsTable());
    EXPECT_TRUE(Descend(out, 255).IsTable());

    // One level more: the table past the limit is left out, the rest stays.
    EXPECT_TRUE(Decode(LuaNested(257), out) && out.IsTable());
    EXPECT_TRUE(Descend(out, 255).IsTable());
    EXPECT_TRUE(Descend(out, 256).IsNil());

    // A 64 KB message of table-begin tags: refused, not a stack overflow.
    EXPECT_TRUE(DecodeFails(std::string(65535, '\x04')));
    EXPECT_TRUE(DecodeFails(std::string(1, '\x04') + LuaString("k") + std::string(60000, '\x04')));
  }

  void TestLuaDeepFieldKeepsSiblings()
  {
    LuaPlus::LuaObject out;
    const std::string table = LuaTable(
      LuaString("a") + LuaNumber(1.0f) + LuaString("deep") + LuaNested(300) + LuaString("b") + LuaString("kept")
    );
    EXPECT_TRUE(Decode(table, out) && out.IsTable());
    EXPECT_TRUE(out["a"].IsNumber() && out["a"].GetNumber() == 1.0);
    EXPECT_TRUE(out["b"].IsString() && std::strcmp(out["b"].GetString(), "kept") == 0);
    EXPECT_TRUE(out["deep"].IsTable());
  }

  void TestLuaLobbyRelayDepth()
  {
    // FAF's lobby: a joiner's AddPlayer {Type, PlayerOptions = {...}} reaches
    // everyone two levels deeper in the host's {Type, GameInfo = {PlayerOptions
    // = {[slot] = {...}}}} Launch message. A field the host accepted must not
    // make the Launch undecodable.
    const std::string field = LuaString("Junk") + LuaNested(254);
    const std::string addPlayer =
      LuaTable(LuaString("Type") + LuaString("AddPlayer") + LuaString("PlayerOptions") + LuaTable(field));
    const std::string launch = LuaTable(
      LuaString("Type") + LuaString("Launch") + LuaString("GameInfo") +
      LuaTable(
        LuaString("PlayerOptions") +
        LuaTable(LuaNumber(1.0f) + LuaTable(LuaString("PlayerName") + LuaString("p") + field))
      )
    );

    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(addPlayer, out) && out.IsTable());
    EXPECT_TRUE(Decode(launch, out) && out.IsTable());
    EXPECT_EQ(std::strcmp(out["Type"].GetString(), "Launch"), 0);
    EXPECT_TRUE(out["GameInfo"]["PlayerOptions"][1]["PlayerName"].IsString());
  }

  void TestLuaLocalDecodeHasNoNestingLimit()
  {
    // The sim's Sync table can hold a remote table a few levels down.
    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(LuaNested(300), out, DecodeMode::Local) && out.IsTable());
  }

  void TestLuaMalformedTables()
  {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    EXPECT_TRUE(DecodeFails(LuaTable(LuaNil() + LuaString("v"))));               // nil key
    EXPECT_TRUE(DecodeFails(LuaTable(LuaString("k") + LuaNil())));               // nil value
    EXPECT_TRUE(DecodeFails(LuaTable(LuaNumber(nan) + LuaString("v"))));         // NaN key
    EXPECT_TRUE(DecodeFails(LuaTable(LuaString("k") + std::string(1, '\x09')))); // unknown tag as value
    EXPECT_TRUE(DecodeFails(LuaTable(std::string(1, '\x09') + LuaString("v")))); // unknown tag as key

    // Truncated anywhere inside a table.
    const std::string table = LuaTable(LuaString("key") + LuaNumber(3.0f));
    for (std::size_t length = 1; length < table.size(); ++length) {
      EXPECT_TRUE(DecodeFails(table.substr(0, length)));
    }
  }

  // --- Lua encoding ------------------------------------------------------------------------

  // Runs `script` in the test state and returns global `name`.
  LuaPlus::LuaObject LuaGlobal(
    const char* const script,
    const char* const name
  )
  {
    LuaPlus::LuaState& state = TestLuaState();
    (void)lua_dostring(state.GetCState(), script);
    return state.GetGlobal(name);
  }

  std::string Encode(
    LuaPlus::LuaObject value,
    bool& encoded
  )
  {
    scfa::MemBufferStream stream(256u);
    encoded = value.ToByteStream(stream);
    return std::string(stream.mWriteStart, stream.BytesWritten());
  }

  void TestLuaEncoderLeavesOutWhatItCannotCarry()
  {
    bool encoded = true;
    const std::string bytes =
      Encode(LuaGlobal("scfa_test_t = { a = 1, f = print, b = 'x', [print] = 2 }", "scfa_test_t"), encoded);
    EXPECT_FALSE(encoded);

    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(bytes, out) && out.IsTable());
    EXPECT_TRUE(out["a"].IsNumber() && out["a"].GetNumber() == 1.0);
    EXPECT_TRUE(out["b"].IsString());
    EXPECT_TRUE(out["f"].IsNil());
  }

  void TestLuaEncoderStopsAtCycles()
  {
    bool encoded = true;
    const std::string bytes = Encode(
      LuaGlobal(
        "scfa_test_c = { n = 1 } scfa_test_c.self = scfa_test_c scfa_test_c.sub = { up = scfa_test_c, v = 2 }",
        "scfa_test_c"
      ),
      encoded
    );
    EXPECT_FALSE(encoded);

    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(bytes, out) && out.IsTable());
    EXPECT_TRUE(out["n"].IsNumber());
    EXPECT_TRUE(out["self"].IsNil());
    EXPECT_TRUE(out["sub"]["v"].IsNumber() && out["sub"]["up"].IsNil());
  }

  void TestLuaEncoderDepthLimit()
  {
    bool encoded = true;
    const std::string bytes = Encode(
      LuaGlobal("local t = {} scfa_test_d = t for i = 1, 1500 do local n = {} t.k = n t = n end", "scfa_test_d"),
      encoded
    );
    EXPECT_FALSE(encoded);

    LuaPlus::LuaObject out;
    EXPECT_TRUE(Decode(bytes, out, DecodeMode::Local) && out.IsTable());
    EXPECT_TRUE(Descend(out, 1023).IsTable());
    EXPECT_TRUE(Descend(out, 1024).IsNil());
  }

  void TestLuaEncoderValidDataUnchanged()
  {
    // What the encoder could always write is written byte for byte as before.
    LuaPlus::LuaObject value;
    EXPECT_TRUE(Decode(LuaNested(300), value, DecodeMode::Local));
    bool encoded = false;
    EXPECT_EQ(Encode(value, encoded), LuaNested(300));
    EXPECT_TRUE(encoded);

    const std::string flat = LuaTable(LuaString("k") + LuaNumber(2.5f));
    EXPECT_TRUE(Decode(flat, value));
    EXPECT_TRUE(Encode(value, encoded) == flat && encoded);
  }

  // --- Message framing ---------------------------------------------------------------------

  void TestMessageFraming()
  {
    {
      // A header whose size is below the 3-byte header itself never frames.
      const std::string wire = Bytes{}.U8(106).U8(2).U8(0).Raw("xyz").data;
      const scfa::MemBuffer<const char> buffer = scfa::CopyMemBuffer(wire.data(), wire.size());
      scfa::MemBufferStream stream(buffer);
      CMessage msg;
      EXPECT_FALSE(msg.Read(&stream));
      EXPECT_TRUE(msg.HasInvalidLength());
    }
    {
      const std::string wire = Bytes{}.U8(106).U8(5).U8(0).Raw("ab").data;
      const scfa::MemBuffer<const char> buffer = scfa::CopyMemBuffer(wire.data(), wire.size());
      scfa::MemBufferStream stream(buffer);
      CMessage msg;
      EXPECT_TRUE(msg.Read(&stream));
      EXPECT_FALSE(msg.HasInvalidLength());
      EXPECT_EQ(msg.GetMessageSize(), 2);
    }
  }

  // --- Command-stream decoder --------------------------------------------------------------

  class CountingSink final : public ICommandSink
  {
  public:
    int calls[24]{};
    int total = 0;
    EntId lastEntity = 0;

    void Note(
      const ECmdStreamOp op
    )
    {
      ++calls[static_cast<int>(op)];
      ++total;
    }

    void SetCommandSource(
      CommandSourceId
    ) override
    {
      Note(ECmdStreamOp::CMDST_SetCommandSource);
    }
    void OnCommandSourceTerminated() override
    {
      Note(ECmdStreamOp::CMDST_CommandSourceTerminated);
    }
    void VerifyChecksum(
      scfa::MD5Digest const&,
      CSeqNo
    ) override
    {
      Note(ECmdStreamOp::CMDST_VerifyChecksum);
    }
    void RequestPause() override
    {
      Note(ECmdStreamOp::CMDST_RequestPause);
    }
    void Resume() override
    {
      Note(ECmdStreamOp::CMDST_Resume);
    }
    void SingleStep() override
    {
      Note(ECmdStreamOp::CMDST_SingleStep);
    }
    void CreateUnit(
      uint32_t,
      RResId const&,
      SCoordsVec2 const&,
      float
    ) override
    {
      Note(ECmdStreamOp::CMDST_CreateUnit);
    }
    void CreateProp(
      const char*,
      moho::math::Vector3f const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_CreateProp);
    }
    void DestroyEntity(
      const EntId id
    ) override
    {
      lastEntity = id;
      Note(ECmdStreamOp::CMDST_DestroyEntity);
    }
    void WarpEntity(
      EntId,
      VTransform const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_WarpEntity);
    }
    void ProcessInfoPair(
      EntId,
      scfa::StrArg,
      scfa::StrArg
    ) override
    {
      Note(ECmdStreamOp::CMDST_ProcessInfoPair);
    }
    void IssueCommand(
      BVSet<EntId, EntIdUniverse> const&,
      SSTICommandIssueData const&,
      bool
    ) override
    {
      Note(ECmdStreamOp::CMDST_IssueCommand);
    }
    void IssueFactoryCommand(
      BVSet<EntId, EntIdUniverse> const&,
      SSTICommandIssueData const&,
      bool
    ) override
    {
      Note(ECmdStreamOp::CMDST_IssueFactoryCommand);
    }
    void IncreaseCommandCount(
      CmdId,
      int
    ) override
    {
      Note(ECmdStreamOp::CMDST_IncreaseCommandCount);
    }
    void DecreaseCommandCount(
      CmdId,
      int
    ) override
    {
      Note(ECmdStreamOp::CMDST_DecreaseCommandCount);
    }
    void SetCommandTarget(
      CmdId,
      SSTITarget const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_SetCommandTarget);
    }
    void SetCommandType(
      CmdId,
      EUnitCommandType
    ) override
    {
      Note(ECmdStreamOp::CMDST_SetCommandType);
    }
    void SetCommandCells(
      CmdId,
      scfa::core::FastVector<SOCellPos> const&,
      moho::math::Vector3<float> const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_SetCommandCells);
    }
    void RemoveCommandFromUnitQueue(
      CmdId,
      EntId
    ) override
    {
      Note(ECmdStreamOp::CMDST_RemoveCommandFromQueue);
    }
    void ExecuteLuaInSim(
      const char*,
      LuaPlus::LuaObject const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_ExecuteLuaInSim);
    }
    void LuaSimCallback(
      const char*,
      LuaPlus::LuaObject const&,
      BVSet<EntId, EntIdUniverse> const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_LuaSimCallback);
    }
    void ExecuteDebugCommand(
      const char*,
      moho::math::Vector3<float> const&,
      uint32_t,
      BVSet<EntId, EntIdUniverse> const&
    ) override
    {
      Note(ECmdStreamOp::CMDST_DebugCommand);
    }
    void AdvanceBeat(
      int
    ) override
    {
      Note(ECmdStreamOp::CMDST_Advance);
    }
    void EndGame() override
    {
      Note(ECmdStreamOp::CMDST_EndGame);
    }
  };

  struct DecoderFixture
  {
    CountingSink sink;
    fa::auto_ptr<scfa::Stream> recording;
    CDecoder decoder{&sink, recording, nullptr, &TestLuaState()};

    void Feed(
      const ECmdStreamOp op,
      const std::string& payload
    )
    {
      CMessage msg = MakeMessage(op, payload);
      decoder.ReceiveMessage(&msg, nullptr);
    }
  };

  void TestDecoderEmptyPayloads()
  {
    DecoderFixture f;
    for (int op = 0; op < 256; ++op) {
      f.Feed(static_cast<ECmdStreamOp>(op), std::string{});
    }
    // Only the opcodes without a payload get through.
    const int payloadless[] = {2, 4, 5, 6, 23};
    for (const int op : payloadless) {
      EXPECT_EQ(f.sink.calls[op], 1);
    }
    EXPECT_EQ(f.sink.total, 5);
  }

  void TestDecoderTruncation()
  {
    const std::string entities = Bytes{}.U32(2).I32(5).I32(9).data;
    const struct
    {
      ECmdStreamOp op;
      std::string payload;
    } commands[] = {
      {ECmdStreamOp::CMDST_DestroyEntity, Bytes{}.I32(42).data},
      {ECmdStreamOp::CMDST_VerifyChecksum, Bytes{}.Raw(std::string(16, '\x11')).I32(50).data},
      {ECmdStreamOp::CMDST_SetCommandCells,
       Bytes{}.I32(7).I32(1).Raw(std::string(sizeof(SOCellPos), '\x01')).F32(1).F32(2).F32(3).data},
      {ECmdStreamOp::CMDST_LuaSimCallback,
       Bytes{}.Str("Ping").Raw(LuaTable(LuaString("k") + LuaNumber(1))).Raw(entities).data},
      {ECmdStreamOp::CMDST_DebugCommand, Bytes{}.Str("dbg").F32(0).F32(0).F32(0).U8(1).Raw(entities).data},
    };

    for (const auto& command : commands) {
      DecoderFixture f;
      for (std::size_t length = 0; length < command.payload.size(); ++length) {
        f.Feed(command.op, command.payload.substr(0, length));
      }
      EXPECT_EQ(f.sink.total, 0);
      f.Feed(command.op, command.payload);
      EXPECT_TRUE(f.sink.calls[static_cast<int>(command.op)] == 1);
    }
  }

  void TestDecoderCounts()
  {
    DecoderFixture f;
    const std::string args = LuaTable(std::string{});

    // An entity count far beyond the message.
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(args).U32(0xFFFFFFFFu).data);
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(args).U32(1000).I32(1).data);
    // Ids of two types.
    f.Feed(
      ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(args).U32(2).U32(0x00000001u).U32(0xF0000001u).data
    );
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(args).U32(3).U32(1).U32(0x10000001u).U32(2).data);
    // Cell counts that are negative or larger than the message.
    f.Feed(ECmdStreamOp::CMDST_SetCommandCells, Bytes{}.I32(7).I32(-1).F32(0).F32(0).F32(0).data);
    f.Feed(ECmdStreamOp::CMDST_SetCommandCells, Bytes{}.I32(7).I32(0x7FFFFFFF).F32(0).F32(0).F32(0).data);
    EXPECT_EQ(f.sink.total, 0);

    // The same commands, well formed.
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(args).U32(2).U32(1).U32(0x00000009u).data);
    f.Feed(ECmdStreamOp::CMDST_SetCommandCells, Bytes{}.I32(7).I32(0).F32(0).F32(0).F32(0).data);
    EXPECT_TRUE(f.sink.calls[static_cast<int>(ECmdStreamOp::CMDST_LuaSimCallback)] == 1);
    EXPECT_TRUE(f.sink.calls[static_cast<int>(ECmdStreamOp::CMDST_SetCommandCells)] == 1);
  }

  void TestDecoderLuaPayloads()
  {
    DecoderFixture f;
    const std::string none = Bytes{}.U32(0).data;
    const float nan = std::numeric_limits<float>::quiet_NaN();

    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(LuaTable(LuaNil() + LuaNumber(1))).Raw(none).data);
    f.Feed(
      ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(LuaTable(LuaNumber(nan) + LuaNumber(1))).Raw(none).data
    );
    f.Feed(ECmdStreamOp::CMDST_ExecuteLuaInSim, Bytes{}.Str("fn").Raw(std::string(60000, '\x04')).data);
    EXPECT_EQ(f.sink.total, 0);

    // Deep arguments are cut at the nesting limit, not refused.
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(LuaNested(200)).Raw(none).data);
    f.Feed(ECmdStreamOp::CMDST_LuaSimCallback, Bytes{}.Str("cb").Raw(LuaNested(300)).Raw(none).data);
    EXPECT_TRUE(f.sink.calls[static_cast<int>(ECmdStreamOp::CMDST_LuaSimCallback)] == 2);
  }

  void TestDecoderValidCommand()
  {
    DecoderFixture f;
    f.Feed(ECmdStreamOp::CMDST_DestroyEntity, Bytes{}.I32(0x00100007).data);
    EXPECT_TRUE(f.sink.calls[static_cast<int>(ECmdStreamOp::CMDST_DestroyEntity)] == 1);
    EXPECT_EQ(f.sink.lastEntity, 0x00100007);
  }

  // --- Connections -------------------------------------------------------------------------

  class FakeConnection final : public INetConnection
  {
  public:
    u_long address;
    u_short port;
    int writes = 0;
    int destroyRequests = 0;

    FakeConnection(
      const u_long addr,
      const u_short p
    )
      : address(addr)
      , port(p)
    {}

    u_long GetAddr() override
    {
      return address;
    }
    u_short GetPort() override
    {
      return port;
    }
    float GetPing() override
    {
      return 0.0f;
    }
    float GetTime() override
    {
      return 0.0f;
    }
    void Write(
      NetDataSpan*
    ) override
    {
      ++writes;
    }
    void Close() override {}
    fa::string ToString() override
    {
      return scfa::STR_Printf("fake:%u", static_cast<unsigned>(port));
    }
    void ScheduleDestroy() override
    {
      ++destroyRequests;
    }
  };

  class FakeConnector final : public INetConnector
  {
  public:
    std::vector<FakeConnection*> connections;
    int connects = 0;
    int linkedAtDestroy = -1; // the connections a receiver was still linked to when Destroy came

    FakeConnection* Last() const
    {
      return connections.empty() ? nullptr : connections.back();
    }

    void Destroy() override
    {
      linkedAtDestroy = 0;
      for (const FakeConnection* const connection : connections) {
        linkedAtDestroy += connection->mLinkages.empty() ? 0 : 1;
      }
    }
    ENetProtocolType GetProtocol() override
    {
      return ENetProtocolType::kUdp;
    }
    u_short GetLocalPort() override
    {
      return 6000;
    }
    INetConnection* Connect(
      const u_long address,
      const u_short port
    ) override
    {
      ++connects;
      connections.push_back(new FakeConnection(address, port));
      return connections.back();
    }
    bool FindNextAddress(
      u_long& address,
      u_short& port
    ) override
    {
      if (incoming.empty()) {
        return false;
      }
      address = incoming.front().first;
      port = incoming.front().second;
      incoming.erase(incoming.begin());
      return true;
    }
    INetConnection* Accept(
      const u_long address,
      const u_short port
    ) override
    {
      connections.push_back(new FakeConnection(address, port));
      return connections.back();
    }
    void Reject(
      u_long,
      u_short
    ) override
    {}
    // Addresses that are trying to connect, for FindNextAddress.
    std::vector<std::pair<u_long, u_short>> incoming;
    // What the messages of the next Pull do.
    std::function<void()> onPull;
    void Pull() override
    {
      if (onPull) {
        std::exchange(onPull, nullptr)();
      }
    }
    void Push() override {}
    void SelectEvent(
      HANDLE
    ) override
    {}
    SSendStampWindow SnapshotSendStamps(
      int32_t
    ) override
    {
      return SSendStampWindow{0, 0};
    }
  };

  // --- Client control messages --------------------------------------------------------------

  class QuietUi final : public IClientMgrUIInterface
  {};

  struct ClientFixture
  {
    QuietUi ui;
    FakeConnection connection{0x7F000001u, 6001};
    // Left alive on purpose: the clients unlink from `connection` on teardown.
    CClientManagerImpl* manager = CLIENT_CreateClientManager(2, nullptr, 0, true);
    CNetClient* remote = nullptr;

    ClientFixture()
    {
      manager->mInterface = &ui;
      manager->CreateLocalClient("local", 0, 1, 0);
      remote = static_cast<CNetClient*>(manager->CreateNetClient("remote", 1, 2, 1, &connection));
    }

    template <class E>
    void Receive(
      const E type,
      const std::string& payload
    )
    {
      CMessage msg = MakeMessage(type, payload);
      remote->ReceiveMessage(&msg, &connection);
    }
  };

  // Wait timing for the Connectivity screen (NetworkWaitTracker): a window of the last
  // 30 s and whole-game totals, from wall-clock samples the test gives it.
  void TestNetworkWaitWindow()
  {
    moho::NetworkWaitTracker tracker;
    tracker.Observe(0, true, 0);
    EXPECT_EQ(tracker.Read(1, 1).waitingMs, 0.0);
    tracker.Observe(1, true, 0b10);
    tracker.Observe(1.2, true, 0b110); // peer 2 joins the stall; peer 1 is still waited on
    tracker.Observe(1.5, true, 0);
    const moho::NetworkWaitMetrics peer1 = tracker.Read(2, 1);
    const moho::NetworkWaitMetrics peer2 = tracker.Read(2, 2);
    EXPECT_NEAR(peer1.waitingMs, 500.0, 0.001);
    EXPECT_NEAR(peer1.longestMs, 500.0, 0.001);
    EXPECT_NEAR(peer2.waitingMs, 300.0, 0.001);
    EXPECT_EQ(peer1.gameWaitEpisodes, 1u); // one stall each, however the other came and went
    EXPECT_EQ(peer2.gameWaitEpisodes, 1u);

    tracker.Observe(1.5, true, 0b10); // a zero-length stall is not a stall
    tracker.Observe(1.5, true, 0);
    tracker.Observe(2, false, 0); // paused time counts for nobody
    tracker.Observe(12, true, 0);
    EXPECT_NEAR(tracker.Read(13, 1).observedSeconds, 3.0, 0.001);
    EXPECT_EQ(tracker.Read(43, 1).waitingMs, 0.0); // older than the 30 s window

    tracker.Observe(43, true, 0b10);
    EXPECT_NEAR(tracker.Read(74, 1).longestMs, 30000.0, 0.001);
    tracker.Observe(74, true, 0b10);
    EXPECT_EQ(tracker.Read(74, 1).gameWaitEpisodes, 1u); // still going: counted when it ends
    tracker.Observe(74, false, 0);                       // a pause ends it
    EXPECT_EQ(tracker.Read(74, 1).gameWaitEpisodes, 2u); // kept after the window drops it
    tracker.Observe(80, true, 0b10);
    tracker.Observe(81, true, 0);
    EXPECT_EQ(tracker.Read(81, 1).gameWaitEpisodes, 3u);

    tracker.Observe(1, true, 0); // the clock went back: a new session starts empty
    EXPECT_EQ(tracker.Read(2, 1).waitingMs, 0.0);
    EXPECT_EQ(tracker.Read(2, 1).gameWaitEpisodes, 0u);
    EXPECT_EQ(tracker.Read(2, 1).gameSeconds, 0.0);
  }

  void TestNetworkWaitGameTotals()
  {
    moho::NetworkWaitTracker tracker;
    tracker.Observe(0, true, 0);
    tracker.Observe(4, true, 0b10); // 4 s running, nobody waited on
    tracker.Observe(5, true, 0);    // 1 s waiting on peer 1
    tracker.Observe(10, false, 0);  // 5 s running, then paused
    tracker.Observe(100, true, 0);  // the pause is not counted
    const moho::NetworkWaitMetrics peer1 = tracker.Read(100, 1);
    EXPECT_NEAR(peer1.gameSeconds, 10.0, 0.001);
    EXPECT_NEAR(peer1.gameWaitPercent, 10.0, 0.001);
    // One 1000 ms episode ended 95 seconds ago, with a prior of ten zero-length episodes.
    const double weight = std::exp2(-95.0 / 300.0);
    EXPECT_NEAR(peer1.gameAverageWaitMs, 1000.0 * weight / (10.0 + weight), 0.001);
    EXPECT_EQ(tracker.Read(100, 2).gameWaitPercent, 0.0);

    // The newer of two episodes carries more weight.
    moho::NetworkWaitTracker stalls;
    stalls.Observe(0, true, 0b10);
    stalls.Observe(0.2, true, 0);
    stalls.Observe(1, true, 0b10);
    stalls.Observe(1.6, true, 0);
    EXPECT_EQ(stalls.Read(2, 1).gameWaitEpisodes, 2u);
    const double older = std::exp2(-1.8 / 300.0);
    const double newer = std::exp2(-0.4 / 300.0);
    EXPECT_NEAR(stalls.Read(2, 1).gameAverageWaitMs, (200.0 * older + 600.0 * newer) / (10.0 + older + newer), 0.001);

    moho::NetworkWaitTracker hitch;
    hitch.Observe(0, true, 0b10);
    hitch.Observe(60, true, 0); // one 60 s gap between samples adds at most 5 s
    EXPECT_NEAR(hitch.Read(60, 1).gameSeconds, moho::NetworkWaitTracker::kMaxSampleGapSeconds, 0.001);
  }

  // Three or two clients with every ack row sized, past the load-in and ready to stall on
  // beat 102: beat 101 ran, and every client has issued and confirmed up to beat 200.
  struct WaitFixture
  {
    QuietUi ui;
    FakeConnection connections[2]{{0x7F000001u, 6001}, {0x7F000002u, 6002}};
    CClientManagerImpl* manager;
    CClientBase* clients[3]{};

    explicit WaitFixture(
      const int count
    )
      : manager(CLIENT_CreateClientManager(static_cast<std::size_t>(count), nullptr, 0, true))
    {
      manager->mInterface = &ui;
      manager->CreateLocalClient("local", 0, 1, 0);
      clients[0] = manager->mClients[0];
      for (int i = 1; i < count; ++i) {
        clients[i] = static_cast<CClientBase*>(
          manager->CreateNetClient(i == 1 ? "a" : "b", i, i + 1, static_cast<uint32_t>(i), &connections[i - 1])
        );
      }
      for (CClientBase* const client : manager->mClients) {
        client->mLatestAckReceived.resize(static_cast<std::size_t>(count), 0);
        for (int32_t& ack : client->mLatestAckReceived) {
          ack = 200;
        }
      }
      manager->mWeAreReady = true;
      manager->mEveryoneIsReady = true;
      manager->mDispatchedBeat = 101;
      manager->mAvailableBeat = 101;
      for (CClientBase* const client : manager->mClients) {
        client->mQueuedBeat = 200;
      }
    }

    // Client `receiver` has confirmed client `sender`'s beats only up to beat 101.
    void Lacks(
      const int receiver,
      const int sender
    )
    {
      clients[receiver]->mLatestAckReceived[static_cast<std::size_t>(sender)] = 101;
      if (receiver == 0) {
        clients[sender]->mQueuedBeat = 101; // what we have not received, we have not queued
      }
    }

    std::vector<moho::NetworkWaitMetrics> WaitFor(
      const int milliseconds
    )
    {
      manager->RecordNetworkWaitDemand(true, true, 102);
      std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
      manager->RefreshNetworkWaitDiagnostics();
      return manager->GetNetworkWaitMetrics();
    }
  };

  // Who a stalled beat waits on, from which client has not confirmed whose beat.
  void TestNetworkWaitBlame()
  {
    const auto bit = [](const unsigned i) {
      return std::uint64_t{1} << i;
    };

    const std::uint64_t all2 = 0b11;
    const std::uint64_t all3 = 0b111;
    const std::uint64_t all4 = 0b1111;

    // B (2) sends late: nobody has it, and B's own confirmation comes with the beat.
    std::uint64_t late[4]{bit(2), bit(2), bit(2), bit(2)};
    EXPECT_EQ(moho::NetworkWaitBlame(late, 4, 0, all4), bit(2));

    // We have B's beat now; A and C have not confirmed it yet.
    std::uint64_t arriving[4]{0, bit(2), 0, bit(2)};
    EXPECT_EQ(moho::NetworkWaitBlame(arriving, 4, 0, all4), bit(2));

    // C (3) has a slow download: it has confirmed nobody's beat.
    std::uint64_t slowDownload[4]{0, 0, 0, bit(0) | bit(1) | bit(2)};
    EXPECT_EQ(moho::NetworkWaitBlame(slowDownload, 4, 0, all4), bit(3));

    // Our (0) upload is slow: nobody has confirmed our beat.
    std::uint64_t ownUpload[4]{0, bit(0), bit(0), bit(0)};
    EXPECT_EQ(moho::NetworkWaitBlame(ownUpload, 4, 0, all4), bit(0));

    // Two players, the other's upload is slow: its beat and its confirmation of ours are late.
    std::uint64_t twoPlayers[2]{bit(1), bit(0) | bit(1)};
    EXPECT_EQ(moho::NetworkWaitBlame(twoPlayers, 2, 0, all2), bit(1));

    // One gap between two clients that both look fine otherwise: either side, so both.
    std::uint64_t single[3]{0, bit(2), 0};
    EXPECT_EQ(moho::NetworkWaitBlame(single, 3, 0, all3), bit(1) | bit(2));

    // Our download is slow: every beat and every confirmation reaches us late, so every
    // other client looks late at once; the link they share is ours.
    std::uint64_t slowOwnDownload[4]{all4 & ~bit(0), all4, all4, all4};
    EXPECT_EQ(moho::NetworkWaitBlame(slowOwnDownload, 4, 0, all4), bit(0));
    // Both others send late, but confirmed our beat on time: they are waited on, not we.
    std::uint64_t twoLate[3]{bit(1) | bit(2), bit(1) | bit(2), bit(1) | bit(2)};
    EXPECT_EQ(moho::NetworkWaitBlame(twoLate, 3, 0, all3), bit(1) | bit(2));
    // Seen live (three players, player 2's upload delayed 1 s): we have its beat, but
    // player 1 has not confirmed it, and player 2 has not confirmed ours or player 1's.
    // The 1-2 gap ties; player 2 has more gaps, and neither 1 nor we are waited on.
    std::uint64_t slowUploadSeen[3]{0, bit(2), bit(0) | bit(1)};
    EXPECT_EQ(moho::NetworkWaitBlame(slowUploadSeen, 3, 0, all3), bit(2));
    // ... but not when an ejected client is the only other one left out.
    std::uint64_t oneLeft[3]{bit(1), bit(1), 0};
    EXPECT_EQ(moho::NetworkWaitBlame(oneLeft, 3, 0, bit(0) | bit(1)), bit(1));

    std::uint64_t none[3]{};
    EXPECT_EQ(moho::NetworkWaitBlame(none, 3, 0, all3), 0u);
  }

  // The client manager counts a wait only while the session asks for a beat a peer
  // has not sent, after the load-in, and stops as soon as the beat arrives.
  void TestNetworkWaitDemand()
  {
    auto* const fixture = new WaitFixture(2); // left alive: the clients unlink from its connections
    CClientManagerImpl* const manager = fixture->manager;
    fixture->Lacks(0, 1); // the remote's beat 102 has not reached us,
    fixture->Lacks(1, 0); // nor its confirmation of ours,
    fixture->Lacks(1, 1); // nor of its own

    // Load-in: the first 100 beats blame nobody.
    manager->mDispatchedBeat = 50;
    manager->mAvailableBeat = 50;
    manager->RecordNetworkWaitDemand(true, true, 51);
    std::this_thread::sleep_for(std::chrono::milliseconds(3));
    manager->RefreshNetworkWaitDiagnostics();
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[1].waitingMs, 0.0);

    manager->mDispatchedBeat = 101;
    manager->mAvailableBeat = 101;
    manager->RecordNetworkWaitDemand(true, false, 102); // beat 102 not due yet: not a stall
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[1].waitingMs, 0.0);

    manager->RecordNetworkWaitDemand(true, true, 102);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    EXPECT_GT(manager->GetNetworkWaitMetrics()[1].waitingMs, 0.0);
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[0].waitingMs, 0.0); // our side is fine

    manager->mAvailableBeat = 102; // the beat arrived: the next sample ends the wait
    manager->RefreshNetworkWaitDiagnostics();
    const double ended = manager->GetNetworkWaitMetrics()[1].waitingMs;
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[1].gameWaitEpisodes, 1u);
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[1].waitingMs, ended);

    manager->RecordNetworkWaitDemand(false, false, 102); // paused: time stops counting
    const double observed = manager->GetNetworkWaitMetrics()[1].observedSeconds;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    EXPECT_EQ(manager->GetNetworkWaitMetrics()[1].observedSeconds, observed);
  }

  // We lack both peers' beat at once: the one link they share is ours, so our own entry
  // is waited on and neither peer's. A beat one peer sends late to everyone is that one's.
  void TestNetworkWaitSharedStall()
  {
    auto* const both = new WaitFixture(3);
    both->Lacks(0, 1);
    both->Lacks(0, 2);
    const std::vector<moho::NetworkWaitMetrics> ours = both->WaitFor(5);
    EXPECT_GT(ours[0].waitingMs, 0.0);
    EXPECT_EQ(ours[1].waitingMs, 0.0);
    EXPECT_EQ(ours[2].waitingMs, 0.0);

    auto* const one = new WaitFixture(3);
    one->Lacks(0, 1);
    one->Lacks(2, 1);
    const std::vector<moho::NetworkWaitMetrics> first = one->WaitFor(5);
    EXPECT_GT(first[1].waitingMs, 0.0);
    EXPECT_EQ(first[0].waitingMs, 0.0);
    EXPECT_EQ(first[2].waitingMs, 0.0);
  }

  // A (1) has sent beat 102 and lacks only B's (2); B has not sent it. Only B is waited on,
  // not A, which is still missing B's beat like we are.
  void TestNetworkWaitLateSender()
  {
    auto* const fixture = new WaitFixture(3);
    fixture->Lacks(0, 2);
    fixture->Lacks(1, 2);
    fixture->Lacks(2, 2);
    const std::vector<moho::NetworkWaitMetrics> waits = fixture->WaitFor(10);
    EXPECT_GT(waits[2].waitingMs, 0.0);
    EXPECT_EQ(waits[1].waitingMs, 0.0);
    EXPECT_EQ(waits[0].waitingMs, 0.0);
  }

  // Neither peer has confirmed our beat 102 although we have theirs: our own connection
  // is the slow one, so the local client is waited on and the peers are not.
  void TestNetworkWaitOwnUpload()
  {
    auto* const fixture = new WaitFixture(3);
    fixture->Lacks(1, 0);
    fixture->Lacks(2, 0);
    const std::vector<moho::NetworkWaitMetrics> waits = fixture->WaitFor(10);
    EXPECT_GT(waits[0].waitingMs, 0.0);
    EXPECT_EQ(waits[1].waitingMs, 0.0);
    EXPECT_EQ(waits[2].waitingMs, 0.0);
  }

  // What IsReadyForBeat lets through is no wait: a client being ejected whose eject comes
  // before the beat, an ejected client's stale confirmations, and a beat this client has
  // not issued yet (our own pacing, not the network).
  void TestNetworkWaitSkips()
  {
    const auto noWaits = [](const std::vector<moho::NetworkWaitMetrics>& waits) {
      for (const moho::NetworkWaitMetrics& wait : waits) {
        EXPECT_EQ(wait.waitingMs, 0.0);
      }
    };

    auto* const ejecting = new WaitFixture(3);
    ejecting->Lacks(0, 2);
    ejecting->Lacks(1, 2);
    ejecting->clients[2]->mEjectPending = true; // no requests: its eject beat is its queued beat, 101
    noWaits(ejecting->WaitFor(5));

    auto* const ejected = new WaitFixture(3);
    ejected->clients[1]->mEjected = true;
    ejected->Lacks(1, 0);
    ejected->Lacks(1, 2);
    noWaits(ejected->WaitFor(5));

    auto* const notIssued = new WaitFixture(3);
    notIssued->Lacks(0, 2);
    notIssued->clients[0]->mQueuedBeat = 1;
    noWaits(notIssued->WaitFor(5));
  }

  void TestClientShortMessages()
  {
    ClientFixture* const f = new ClientFixture();
    for (int type = 0; type < 60; ++type) {
      if (type == static_cast<int>(EClientMsg::CLIMSG_ReceiveChat)) {
        continue; // reaches the UI; covered by its own check below
      }
      f->Receive(static_cast<ECmdStreamOp>(type), std::string{});
      f->Receive(static_cast<ECmdStreamOp>(type), std::string(1, '\x01'));
    }
    f->Receive(EClientMsg::CLIMSG_ReceiveChat, std::string{});
    EXPECT_TRUE(true); // reaching here means nothing escaped
  }

  void TestClientSpeedRequests()
  {
    ClientFixture* const f = new ClientFixture();
    f->Receive(EClientMsg::CLIMSG_AdjustSimSpeed, Bytes{}.I32(1).I32(-1000).data);
    EXPECT_TRUE(f->manager->mGameSpeed == -10);
    f->Receive(EClientMsg::CLIMSG_AdjustSimSpeed, Bytes{}.I32(2).I32(1000).data);
    EXPECT_TRUE(f->manager->mGameSpeed == 50);
    f->Receive(EClientMsg::CLIMSG_AdjustSimSpeed, Bytes{}.I32(3).I32(4).data);
    EXPECT_TRUE(f->manager->mGameSpeed == 4);

    f->Receive(EClientMsg::CLIMSG_IntParam, Bytes{}.I32(-1000).data);
    const int rate = f->manager->GetSimRate();
    EXPECT_TRUE(rate >= -10 && rate <= 50);
  }

  void TestClientEndGameFromPeerIgnored()
  {
    ClientFixture* const f = new ClientFixture();
    const auto before = f->remote->mPipe.GetLength();
    f->Receive(ECmdStreamOp::CMDST_EndGame, std::string{});
    EXPECT_TRUE(f->remote->mPipe.GetLength() == before);

    // An ordinary command still queues.
    f->Receive(ECmdStreamOp::CMDST_DestroyEntity, Bytes{}.I32(1).data);
    EXPECT_TRUE(f->remote->mPipe.GetLength() > before);
  }

  // Show Score closes the peer links. The local end command still needs a beat to reach the sim.
  void TestScoreAfterDisconnect()
  {
    auto* const f = new ClientFixture();
    auto* const manager = f->manager;
    auto* const local = manager->mLocalClient;
    CMessage advance = MakeMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(1).data);
    local->Process(advance);
    manager->DoBeat();
    EXPECT_EQ(manager->mAvailableBeat, 0);
    manager->Disconnect();
    local->Process(advance);
    manager->DoBeat();
    EXPECT_EQ(manager->mAvailableBeat, 2);
    EXPECT_EQ(manager->mFullyQueuedBeat, 2);

    CommandSourceId last = 0u;
    scfa::PipeStream merged;
    local->UpdateState(2, &last, &merged);
    merged.VirtFlush();
    (void)merged.Close(scfa::Stream::ModeSend);
    CMessage message{};
    bool ended = false;
    while (message.ReadMessage(&merged)) {
      ended = ended || message.GetType().raw() == std::to_underlying(ECmdStreamOp::CMDST_EndGame);
      message.Clear();
    }
    EXPECT_TRUE(ended);
  }

  // A replay's viewer has no command source (0xFF): of what its UI sends only leaving the game (`SessionEndGame`, the
  // manager's Disconnect) reaches the sim, so the sim ends the game and the score screen can show (issue #651).
  void TestViewerEndGameReachesTheSim()
  {
    constexpr std::uint8_t kNoSource = 0xFFu;
    QuietUi ui;
    // Left alive on purpose, as in the client fixture.
    CClientManagerImpl* const manager = CLIENT_CreateClientManager(2, nullptr, 0, true);
    manager->mInterface = &ui;
    auto* const viewer = static_cast<CClientBase*>(manager->CreateLocalClient("viewer", 1, 1, kNoSource));

    // The driver's claim at construction, a command from the viewer's UI, leaving, and the beat that carries them.
    CMessage claim = MakeMessage(ECmdStreamOp::CMDST_SetCommandSource, Bytes{}.U8(kNoSource).data);
    viewer->Process(claim);
    CMessage command = MakeMessage(ECmdStreamOp::CMDST_DestroyEntity, Bytes{}.I32(1).data);
    viewer->Process(command);
    manager->Disconnect();
    CMessage advance = MakeMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(1).data);
    viewer->Process(advance);

    CommandSourceId lastEmitted = 0u;
    scfa::PipeStream merged;
    viewer->UpdateState(1, &lastEmitted, &merged);
    merged.VirtFlush();
    (void)merged.Close(scfa::Stream::ModeSend); // the reads below stop at the end instead of waiting for more

    bool endGame = false;
    bool destroyEntity = false;
    CMessage message{};
    while (message.ReadMessage(&merged)) {
      const auto op = static_cast<ECmdStreamOp>(message.GetType().raw());
      endGame = endGame || op == ECmdStreamOp::CMDST_EndGame;
      destroyEntity = destroyEntity || op == ECmdStreamOp::CMDST_DestroyEntity;
      message.Clear();
    }
    EXPECT_TRUE(endGame);
    EXPECT_FALSE(destroyEntity);
    EXPECT_EQ(lastEmitted, static_cast<CommandSourceId>(kNoSource));
  }

  // A replay ends where a message's header claims fewer bytes than a header has, as it does at the end of its file:
  // nothing after such a header can be framed. It waited there for the rest of the message, for good.
  void TestDamagedReplayEnds()
  {
    const CMessage beat = MakeMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(1).data);
    const std::string advance(beat.mBuff.data(), beat.mBuff.size());
    const std::string whole = advance + advance;
    const std::string damaged = whole + std::string("\x05\x01\x00", 3) + advance;
    for (const std::string& replayed : {whole, damaged}) {
      QuietUi ui;
      const std::unique_ptr<CClientManagerImpl> manager(CLIENT_CreateClientManager(2, nullptr, 0, true));
      manager->mInterface = &ui;
      scfa::Stream* stream = new scfa::MemBufferStream(scfa::CopyMemBuffer(replayed.data(), replayed.size()));
      BVIntSet sources{};
      (void)sources.Add(0u);
      auto* const replay = static_cast<CReplayClient*>(manager->CreateReplayClient(&stream, &sources));
      manager->CreateLocalClient("viewer", 1, 1, 0xFFu);

      CommandSourceId lastEmitted = 0u;
      scfa::PipeStream merged;
      for (int played = 1; played <= 2; ++played) {
        replay->Start();
        ASSERT_EQ(replay->mQueuedBeat, static_cast<std::uint32_t>(played));
        EXPECT_FALSE(replay->mEjectPending);
        replay->UpdateState(played, &lastEmitted, &merged);
      }
      replay->Start();
      // The end of a replay: one last empty beat, then the client goes.
      EXPECT_EQ(replay->mQueuedBeat, 3u);
      EXPECT_TRUE(replay->mEjectPending);
    }
  }

  // A rejoin candidate holds its manager, the seat it asks for and a link of the manager's connector. It goes with the
  // manager, and lets go of the link before the connector's Destroy.
  void TestRejoinCandidateGoesWithItsManager()
  {
    constexpr u_long kSeatAddress = 0x0A000002u;
    constexpr u_short kSeatPort = 7001;
    // Left alive on purpose, as the client fixture's connection.
    FakeConnector* const connector = new FakeConnector();
    INetConnection* const seatLink = connector->Connect(kSeatAddress, kSeatPort);
    CClientManagerImpl* const manager = CLIENT_CreateClientManager(2, connector, 0, true);
    manager->CreateLocalClient("local", 0, 1, 0);
    manager->CreateNetClient("remote", 1, 2, 1, seatLink);

    // The seat's player comes back from its old address.
    connector->incoming.emplace_back(kSeatAddress, kSeatPort);
    REJOIN_ServeRestartedPeers(*manager);
    ASSERT_EQ(connector->connections.size(), 2u);
    FakeConnection* const candidateLink = connector->Last();
    ASSERT_FALSE(candidateLink->mLinkages.empty());

    delete manager;
    EXPECT_EQ(connector->linkedAtDestroy, 0);
    EXPECT_TRUE(candidateLink->mLinkages.empty());
    EXPECT_EQ(candidateLink->destroyRequests, 1);
  }

  // What a client that comes back reads from its peers: a report counts once per peer, whole and with beats a game can
  // have. The cut is settled, and told to every peer, only when each of them sent such a one.
  void TestRejoinReportsAreChecked()
  {
    // Left alive on purpose, as the client fixture's connection.
    FakeConnector* const connector = new FakeConnector();
    CClientManagerImpl* const manager = CLIENT_CreateClientManager(3, connector, 0, true);
    manager->CreateLocalClient("local", 0, 1, 0);
    std::vector<CNetClient*> peers{nullptr};
    std::vector<FakeConnection*> links{nullptr};
    for (int index = 1; index < 3; ++index) {
      INetConnection* const link = connector->Connect(0x0A000001u + static_cast<u_long>(index), 7000);
      links.push_back(connector->Last());
      manager->CreateNetClient("remote", index, index + 1, static_cast<CommandSourceId>(index), link);
      peers.push_back(dynamic_cast<CNetClient*>(manager->mClients[static_cast<std::size_t>(index)]));
      ASSERT_NE(peers.back(), nullptr);
    }
    CRejoinFeed feed(
      *manager, std::make_unique<scfa::MemBufferStream>(scfa::CopyMemBuffer("", 0)), 0x7FFFFFFF, true, 1
    );

    const auto report = [&](const int peer, const std::vector<std::int32_t>& beats) {
      CMessage message(EClientMsg::CLIMSG_PeerFeatures);
      CMessageStream stream(message);
      stream.Write(std::to_underlying(EPeerMessageKind::RejoinInfo));
      for (const std::int32_t beat : beats) {
        stream.Write(beat);
      }
      EXPECT_TRUE(feed.TakeIncoming(*peers[static_cast<std::size_t>(peer)], message));
    };
    const auto settled = [&] {
      return links[1]->writes > 0 && links[2]->writes > 0;
    };

    report(1, {100, 103, 103, 102});
    report(1, {100, 103, 103, 102}); // one peer's two reports don't stand for two peers
    EXPECT_FALSE(settled());
    report(2, {});
    report(2, {100, 103});
    report(2, {100, 103, 103}); // one client short
    EXPECT_FALSE(settled());
    report(2, {100, 103, -5, 103});
    report(2, {0x7FFFFFFF, 103, 103, 103});
    report(2, {100, 103, 103, 103, 100, 100, std::numeric_limits<std::int32_t>::min()});
    EXPECT_FALSE(settled());
    report(2, {101, 104, 103, 104});
    EXPECT_TRUE(settled());
  }

  // --- Lobby -------------------------------------------------------------------------------

  constexpr u_long kHostAddress = 0x0A000001u;
  constexpr u_short kHostPort = 7000;
  constexpr int32_t kHostUid = 1;
  constexpr int32_t kLocalUid = 10;

  struct MatchLobbyFixture
  {
    FakeConnector connector;
    CMatchLobby* lobby = nullptr;
    FakeConnection* host = nullptr;

    MatchLobbyFixture()
    {
      LuaPlus::LuaObject lobbyClass;
      lobbyClass.AssignNewTable(&TestLuaState(), 0, 0);
      lobby = new CMatchLobby(lobbyClass, &connector, 16, false, "local", kLocalUid);
      lobby->JoinGame(kHostAddress, kHostPort, "host", kHostUid);
      host = connector.Last();
      Deliver(host, EMatchLobbyMsg::LOBMSG_ConnMade, std::string{});
    }

    template <class E>
    void Deliver(
      FakeConnection* const from,
      const E type,
      const std::string& payload
    )
    {
      CMessage msg = MakeMessage(type, payload);
      lobby->ReceiveMessage(&msg, from);
    }

    SPeer* Peer(
      const int32_t uid
    )
    {
      for (SPeer* const peer : lobby->peers.owners()) {
        if (peer->uid == uid) {
          return peer;
        }
      }
      return nullptr;
    }

    std::string Welcome() const
    {
      return Bytes{}.Str("host").I32(kHostUid).I32(kLocalUid).Str("local").I32(0).data;
    }

    // The address in 4 bytes, as SPeer::SendInfoTo writes it (tests/net/MatchLobbyWireTests.cpp).
    std::string NewPeer(
      const char* name,
      const std::uint32_t address,
      const u_short port,
      const int32_t uid
    ) const
    {
      return Bytes{}.Str(name).Put(address).Put(port).I32(uid).data;
    }
  };

  void TestLobbyJoinHandshake()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    SPeer* const host = f->Peer(kHostUid);
    EXPECT_TRUE(host != nullptr && host->state == ENetworkPlayerState::kConnected);
    EXPECT_TRUE(f->host->writes == 1); // the Join

    // A second connection-made event is the peer's own message: ignored.
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_ConnMade, std::string{});
    EXPECT_TRUE(host->state == ENetworkPlayerState::kConnected);
    EXPECT_TRUE(f->host->writes == 1);

    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_Welcome, f->Welcome());
    EXPECT_TRUE(host->state == ENetworkPlayerState::kEstablished);
  }

  void TestLobbyTruncatedMessages()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    const std::string full[] = {f->Welcome(), f->NewPeer("bob", 0x0A000002u, 7001, 20), Bytes{}.I32(20).data};
    const EMatchLobbyMsg types[] = {
      EMatchLobbyMsg::LOBMSG_Welcome, EMatchLobbyMsg::LOBMSG_NewPeer, EMatchLobbyMsg::LOBMSG_DeletePeer
    };
    for (int i = 0; i < 3; ++i) {
      for (std::size_t length = 0; length < full[i].size(); ++length) {
        f->Deliver(f->host, types[i], full[i].substr(0, length));
      }
    }
    // Every lobby and connection-event type with no payload, from the host.
    for (int type = 100; type < 210; ++type) {
      f->Deliver(f->host, static_cast<EMatchLobbyMsg>(type), std::string{});
    }
    EXPECT_TRUE(f->Peer(20) == nullptr);
    EXPECT_TRUE(f->Peer(kHostUid) != nullptr);
  }

  void TestLobbyHostMessages()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_Welcome, f->Welcome());

    // NewPeer naming us, or a peer twice: refused, lobby keeps going.
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("me", 0x0A000003u, 7002, kLocalUid));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("bob", 0x0A000002u, 7001, 20));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("bob", 0x0A000002u, 7001, 20));
    EXPECT_TRUE(f->Peer(kLocalUid) == nullptr);
    EXPECT_TRUE(f->Peer(20) != nullptr);

    // DeletePeer naming the host itself: ignored.
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DeletePeer, Bytes{}.I32(kHostUid).data);
    EXPECT_TRUE(f->Peer(kHostUid) != nullptr);
    EXPECT_TRUE(f->host->destroyRequests == 0);
    EXPECT_TRUE(f->lobby->peerConnection == f->host);

    // DeletePeer naming another peer still works.
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DeletePeer, Bytes{}.I32(20).data);
    EXPECT_TRUE(f->Peer(20) == nullptr);
  }

  void TestLobbyScriptData()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_Welcome, f->Welcome());
    const int top = lua_gettop(TestLuaState().GetCState());

    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_BroadcastScriptData, LuaNumber(1.0f));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_BroadcastScriptData, LuaString("not a table"));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DirectScriptData, LuaNested(400));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DirectScriptData, std::string(65000, '\x04'));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DirectScriptData, LuaTable(LuaNil() + LuaNumber(1)));
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_DirectScriptData, LuaTable(LuaString("Type") + LuaString("Hi")));

    EXPECT_EQ(lua_gettop(TestLuaState().GetCState()), top);
  }

  void TestLobbyPeerEvents()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_Welcome, f->Welcome());

    // A peer with a higher uid than ours connects to us: we accept it.
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("bob", 0x0A000002u, 7001, 20));
    FakeConnection* const bob = f->connector.Last();
    SPeer* const peer = f->Peer(20);
    EXPECT_TRUE(peer != nullptr && peer->state == ENetworkPlayerState::kPending);
    EXPECT_TRUE(bob != f->host && bob->address == 0x0A000002u && bob->port == 7001);
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_ConnMade, std::string{});
    EXPECT_TRUE(peer->state == ENetworkPlayerState::kWaitingJoin);

    // Connection events sent by the peer itself.
    const int connectsBefore = f->connector.connects;
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_ConnMade, std::string{});
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_ConnFailed, std::string{});
    EXPECT_TRUE(peer->state == ENetworkPlayerState::kWaitingJoin);
    EXPECT_TRUE(f->connector.connects == connectsBefore);
    EXPECT_TRUE(peer->peerConnection == bob);

    // Host-only messages from a peer.
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("eve", 0x0A000004u, 7003, 30));
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_DeletePeer, Bytes{}.I32(kHostUid).data);
    f->Deliver(bob, EMatchLobbyMsg::LOBMSG_Rejected, Bytes{}.Str("nope").data);
    EXPECT_TRUE(f->Peer(30) == nullptr);
    EXPECT_TRUE(f->Peer(kHostUid) != nullptr);

    // The peer's Join, truncated at every length, then whole.
    const std::string join = Bytes{}.Str("bob").I32(20).data;
    for (std::size_t length = 0; length < join.size(); ++length) {
      f->Deliver(bob, EMatchLobbyMsg::LOBMSG_Join, join.substr(0, length));
    }
    EXPECT_TRUE(f->Peer(20) != nullptr);
  }

  // From the connector's Destroy on, its thread deletes the connections and their receiver linkages
  // (CNetUDPConnector::Entry).
  void TestLobbyLetsGoOfItsConnectionsBeforeDestroyingTheConnector()
  {
    MatchLobbyFixture* const f = new MatchLobbyFixture();
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_Welcome, f->Welcome());
    f->Deliver(f->host, EMatchLobbyMsg::LOBMSG_NewPeer, f->NewPeer("bob", 0x0A000002u, 7001, 20));
    ASSERT_EQ(f->connector.connections.size(), 2u);
    ASSERT_FALSE(f->host->mLinkages.empty());
    ASSERT_FALSE(f->connector.Last()->mLinkages.empty());

    delete f->lobby;
    f->lobby = nullptr;
    EXPECT_EQ(f->connector.linkedAtDestroy, 0);
  }

  // A message of the lobby's own pull can end it: FAF's script destroys the lobby in `Ejected` and `ConnectionFailed`.
  // The lobby lives in memory of the test, which is cleared with its end, so a pull that goes on with it stops here.
  void TestLobbyCanEndInItsOwnPull()
  {
    LuaPlus::LuaObject lobbyClass;
    lobbyClass.AssignNewTable(&TestLuaState(), 0, 0);
    FakeConnector connector;
    alignas(CMatchLobby) std::byte memory[sizeof(CMatchLobby)];
    auto* const lobby =
      ::new (static_cast<void*>(memory)) CMatchLobby(lobbyClass, &connector, 16, false, "local", kLocalUid);
    bool ended = false;
    connector.onPull = [&] {
      lobby->~CMatchLobby();
      std::memset(memory, 0, sizeof(memory));
      ended = true;
    };
    WIN_GetBeforeEventsStage().UserFrame();
    EXPECT_TRUE(ended);
  }

#if SCFA_SERVER_MODE
  // The lobby's host on a game server: each map its lobby changes to goes to the server, which says at once whether it
  // can play it. Nothing else the lobby broadcasts does.
  void TestLobbyHostTellsTheServerItsMap()
  {
    namespace net = scfa::remote::net;
    class Received final : public net::CServerLinks::IEvents
    {
    public:
      std::vector<std::vector<std::uint8_t>> messages;
      void OnJoined(
        std::int32_t,
        const net::SEndpoint&,
        bool
      ) override
      {}
      void OnMessage(
        std::int32_t,
        const std::vector<std::uint8_t>& message
      ) override
      {
        messages.push_back(message);
      }
      void OnLost(
        std::int32_t
      ) override
      {}
    } received;
    ASSERT_EQ(::_putenv_s("SCFA_SERVER_LOCAL_ADDRESS", "127.0.0.1"), 0);
    net::CServerLinks server;
    ASSERT_TRUE(server.Open(net::SEndpoint{0x7F000001u, 0u}).has_value());
    server.AddPlayer(kLocalUid, net::MakeToken("seat"));
    const auto started = std::chrono::steady_clock::now();
    const auto pump = [&](const auto& done) {
      const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
      while (!done() && std::chrono::steady_clock::now() < until) {
        const auto now = std::chrono::steady_clock::now() - started;
        server.Pump(
          1u + static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(now).count()), received
        );
        scfa::remote::KeepServerSessionAlive();
        server.Wait(1);
      }
      return done();
    };
    scfa::remote::SServerConnectRequest request;
    ASSERT_TRUE(
      scfa::remote::MakeServerConnectRequest(
        "127.0.0.1:" + std::to_string(server.Local().port), "seat", kLocalUid, request
      )
    );
    std::string error;
    ASSERT_TRUE(scfa::remote::BeginServerSession(request, error)) << error;
    auto session = scfa::remote::EServerSessionStart::NotRequested;
    ASSERT_TRUE(pump([&] {
      if (session == scfa::remote::EServerSessionStart::NotRequested) {
        session = scfa::remote::PollServerSession(+[] {
          return true;
        }, error);
      }
      return session != scfa::remote::EServerSessionStart::NotRequested;
    }));
    ASSERT_EQ(session, scfa::remote::EServerSessionStart::Started) << error;

    LuaPlus::LuaState& state = TestLuaState();
    LuaPlus::LuaObject lobbyClass;
    lobbyClass.AssignNewTable(&state, 0, 0);
    FakeConnector connector;
    auto* const lobby = new CMatchLobby(lobbyClass, &connector, 16, false, "local", kLocalUid);
    lobby->HostGame();
    const auto broadcast = [&](const char* const type, const char* const option, const char* const value) {
      LuaPlus::LuaObject options;
      options.AssignNewTable(&state, 0, 0);
      options.SetString(option, value);
      LuaPlus::LuaObject message;
      message.AssignNewTable(&state, 0, 0);
      message.SetString("Type", type);
      message.SetObject("Options", options);
      lobby->BroadcastScriptData(message);
    };
    broadcast("GameOptions", "Victory", "domination");
    broadcast("PlayerOptions", "ScenarioFile", "/maps/no/no_scenario.lua");
    broadcast("GameOptions", "ScenarioFile", "/maps/duel/duel_scenario.lua");
    EXPECT_TRUE(pump([&] {
      return !received.messages.empty();
    }));
    ASSERT_EQ(received.messages.size(), 1u);
    const std::vector<std::uint8_t>& frame = received.messages.front();
    ASSERT_GT(frame.size(), 2u);
    EXPECT_EQ(frame[0], std::to_underlying(net::ESeatMessage::Lobby));
    EXPECT_EQ(frame[1], 0u); // to the server itself
    std::string picked;
    ASSERT_TRUE(net::IsMapPick(std::span<const std::uint8_t>(frame).subspan(2), picked));
    EXPECT_EQ(picked, "/maps/duel/duel_scenario.lua");

    delete lobby;
    scfa::remote::EndServerSession(0);
    ASSERT_EQ(::_putenv_s("SCFA_SERVER_LOCAL_ADDRESS", ""), 0);
  }
#endif

  // --- Order stream check ------------------------------------------------------------------

  std::string HexOf(
    const scfa::SHA256::Digest& digest
  )
  {
    static const char* const kHex = "0123456789abcdef";
    std::string out;
    for (const std::uint8_t byte : digest) {
      out += kHex[byte >> 4];
      out += kHex[byte & 15];
    }
    return out;
  }

  void TestSha256Vectors()
  {
    const auto hashOf = [](const std::string& text) {
      scfa::SHA256 hash;
      hash.Update(text.data(), text.size());
      return HexOf(hash.Snapshot());
    };
    EXPECT_EQ(hashOf(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(hashOf("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const std::string twoBlocks = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    EXPECT_EQ(hashOf(twoBlocks), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

    // In pieces, and with a snapshot in between, it is the same hash.
    scfa::SHA256 pieces;
    for (const char c : twoBlocks) {
      pieces.Update(&c, 1);
      (void)pieces.Snapshot();
    }
    EXPECT_EQ(HexOf(pieces.Snapshot()), hashOf(twoBlocks));
  }

  CMessage CommandMessage(
    const ECmdStreamOp op,
    const std::string& payload
  )
  {
    return MakeMessage(op, payload);
  }

  void TestStreamCheckReports()
  {
    CommandStreamCheck check(3, false);
    const CMessage advance = CommandMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(1).data);

    // Stream 0 reaches beats 1 and 2 here; client 1 reports the same hashes.
    check.Append(0, advance);
    const auto beat1 = check.NoteBoundary(0, 1);
    check.Append(0, advance);
    const auto beat2 = check.NoteBoundary(0, 2);
    check.NoteReport(1, 0, 1, beat1);
    check.NoteReport(1, 0, 2, beat2);
    EXPECT_FALSE(check.Diverged());

    // A reporter ahead of us waits until we get there, then matches.
    check.NoteReport(2, 0, 3, beat2); // wrong hash, but not checkable yet
    EXPECT_FALSE(check.Diverged());
    check.Append(0, CommandMessage(ECmdStreamOp::CMDST_DestroyEntity, Bytes{}.I32(5).data));
    check.Append(0, advance);
    (void)check.NoteBoundary(0, 3);
    EXPECT_TRUE(check.Diverged());
    EXPECT_TRUE(check.FirstDivergence().sender == 0 && check.FirstDivergence().reporter == 2);
    EXPECT_EQ(check.FirstDivergence().beat, 3);

    // A beat the stream never stopped at is a different stream too.
    CommandStreamCheck other(2, false);
    other.Append(0, CommandMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(2).data));
    const auto twoBeats = other.NoteBoundary(0, 2);
    other.NoteReport(1, 0, 1, twoBeats);
    EXPECT_TRUE(other.Diverged());
  }

  // Three client managers wired together in memory: player m's manager has its
  // local client at index m and a CNetClient for each other player, whose
  // connection hands what it writes to that player's manager.
  struct Wire
  {
    struct Packet
    {
      int toManager;
      int fromIndex;
      std::string bytes;
    };
    std::vector<Packet> queue;
  };

  class WireConnection final : public INetConnection
  {
  public:
    Wire* wire = nullptr;
    int toManager = 0;
    int fromIndex = 0;

    u_long GetAddr() override
    {
      return 0x7F000001u;
    }
    u_short GetPort() override
    {
      return static_cast<u_short>(7000 + toManager);
    }
    float GetPing() override
    {
      return 0.0f;
    }
    float GetTime() override
    {
      return 0.0f;
    }
    void Write(
      NetDataSpan* const data
    ) override
    {
      wire->queue.push_back(
        {toManager, fromIndex, std::string(reinterpret_cast<const char*>(data->start), data->size())}
      );
    }
    void Close() override {}
    fa::string ToString() override
    {
      return "wire";
    }
    void ScheduleDestroy() override {}
  };

  struct ThreePlayerGame
  {
    static constexpr int kPlayers = 3;
    Wire wire;
    QuietUi ui;
    WireConnection connections[kPlayers][kPlayers];
    CClientManagerImpl* managers[kPlayers]{};

    ThreePlayerGame()
    {
      for (int m = 0; m < kPlayers; ++m) {
        managers[m] = CLIENT_CreateClientManager(kPlayers, nullptr, 0, false);
        managers[m]->mInterface = &ui;
        managers[m]->CreateLocalClient(scfa::STR_Printf("p%d", m).c_str(), m, m + 1, static_cast<unsigned>(m));
        for (int p = 0; p < kPlayers; ++p) {
          if (p == m) {
            continue;
          }
          WireConnection& connection = connections[m][p];
          connection.wire = &wire;
          connection.toManager = p;
          connection.fromIndex = m;
          managers[m]->CreateNetClient(
            scfa::STR_Printf("p%d", p).c_str(), p, p + 1, static_cast<unsigned>(p), &connection
          );
        }
      }
    }

    void Deliver(
      const int toManager,
      const int fromIndex,
      CMessage& msg
    )
    {
      auto* const receiver = static_cast<CNetClient*>(managers[toManager]->mClients[fromIndex]);
      receiver->ReceiveMessage(&msg, &connections[toManager][fromIndex]);
    }

    void Deliver(
      const Wire::Packet& packet
    )
    {
      CMessage msg(static_cast<ECmdStreamOp>(static_cast<std::uint8_t>(packet.bytes[0])));
      if (packet.bytes.size() > 3) {
        msg.Append(packet.bytes.data() + 3, packet.bytes.size() - 3);
      }
      Deliver(packet.toManager, packet.fromIndex, msg);
    }

    // Delivers everything sent so far, including what the deliveries send.
    void Pump()
    {
      while (!wire.queue.empty()) {
        const Wire::Packet packet = wire.queue.front();
        wire.queue.erase(wire.queue.begin());
        Deliver(packet);
      }
    }

    // Delivers up to `limit` packets as a laggy network would: connections in
    // a random order, each connection's packets still in order.
    void PumpShuffled(
      std::mt19937& random,
      std::size_t limit
    )
    {
      for (; limit > 0 && !wire.queue.empty(); --limit) {
        const std::size_t pick = std::uniform_int_distribution<std::size_t>(0, wire.queue.size() - 1)(random);
        const int toManager = wire.queue[pick].toManager;
        const int fromIndex = wire.queue[pick].fromIndex;
        const auto oldest = std::find_if(wire.queue.begin(), wire.queue.end(), [&](const Wire::Packet& packet) {
          return packet.toManager == toManager && packet.fromIndex == fromIndex;
        });
        const Wire::Packet packet = *oldest;
        wire.queue.erase(oldest);
        Deliver(packet);
      }
    }

    // Player m sends one beat: a checksum report, then an advance.
    void SendBeat(
      const int m,
      const int beat
    )
    {
      const std::string hash(16, static_cast<char>(0x40 + (m * 7 + beat) % 64));
      CMessage checksum = CommandMessage(ECmdStreamOp::CMDST_VerifyChecksum, Bytes{}.Raw(hash).I32(beat).data);
      managers[m]->ProcessClients(checksum);
      CMessage advance = CommandMessage(ECmdStreamOp::CMDST_Advance, Bytes{}.I32(1).data);
      managers[m]->ProcessClients(advance);
    }

    bool AnyDiverged() const
    {
      for (const CClientManagerImpl* const manager : managers) {
        if (manager->mStreamCheck->Diverged() || manager->mStreamCheck->HasFindings()) {
          return true;
        }
      }
      return false;
    }
  };

  // What Queue Over Reclaim and Queue Over Dying Structures ask: with a player who doesn't announce the feature
  // (net_PeerFeatures off, though the engine has it) no player has it, that one included; once all did, all have it.
  void TestEveryPlayerHasAFeatureOrNone()
  {
    // Left alive on purpose, as in the client tests.
    ThreePlayerGame* const game = new ThreePlayerGame();
    const auto announceAs = [game](const int player, const std::int32_t switchValue) {
      const std::int32_t before = std::exchange(net_PeerFeatures, switchValue);
      game->managers[player]->mPeerFeatures->Announce(*game->managers[player]);
      net_PeerFeatures = before;
      game->Pump();
    };
    const auto havingIt = [game] {
      std::string players;
      for (int m = 0; m < ThreePlayerGame::kPlayers; ++m) {
        CClientManagerImpl& manager = *game->managers[m];
        if (manager.mPeerFeatures->EveryPlayerSupports(manager, EPeerFeature::QueueOverDying)) {
          players += static_cast<char>('0' + m);
        }
      }
      return players;
    };

    EXPECT_EQ(havingIt(), "");
    announceAs(0, 1);
    announceAs(1, 1);
    announceAs(2, 0);
    EXPECT_EQ(havingIt(), "");
    announceAs(2, 1);
    EXPECT_EQ(havingIt(), "012");

    // A silent player has it again once the others are gone, as in a game alone.
    ThreePlayerGame* const silent = new ThreePlayerGame();
    CClientManagerImpl& last = *silent->managers[0];
    EXPECT_FALSE(last.mPeerFeatures->EveryPlayerSupports(last, EPeerFeature::QueueOverDying));
    last.mClients[1]->mEjected = true;
    EXPECT_FALSE(last.mPeerFeatures->EveryPlayerSupports(last, EPeerFeature::QueueOverDying));
    last.mClients[2]->mEjected = true;
    EXPECT_TRUE(last.mPeerFeatures->EveryPlayerSupports(last, EPeerFeature::QueueOverDying));
  }

  void TestStreamCheckLagAndReordering()
  {
    // Players run at their own pace (player 2 falls far behind, then catches
    // up) and packets cross the wire in a random order. Nothing may be found.
    std::mt19937 random(20261025u);
    ThreePlayerGame* const game = new ThreePlayerGame();
    constexpr int kBeats = 300;
    const int pacePercent[ThreePlayerGame::kPlayers] = {90, 60, 25};
    int sent[ThreePlayerGame::kPlayers] = {};
    while (sent[0] < kBeats || sent[1] < kBeats || sent[2] < kBeats) {
      for (int m = 0; m < ThreePlayerGame::kPlayers; ++m) {
        if (sent[m] < kBeats && static_cast<int>(random() % 100) < pacePercent[m]) {
          game->SendBeat(m, ++sent[m]);
        }
      }
      game->PumpShuffled(random, random() % 16);
    }
    game->Pump();

    EXPECT_FALSE(game->AnyDiverged());
    for (const CClientManagerImpl* const manager : game->managers) {
      for (const CClientBase* const client : manager->mClients) {
        EXPECT_TRUE(client->mQueuedBeat == static_cast<std::uint32_t>(kBeats));
      }
    }
  }

  void TestStreamCheckFalseReportProvesNothing()
  {
    ThreePlayerGame* const game = new ThreePlayerGame();
    for (int beat = 1; beat <= 5; ++beat) {
      for (int m = 0; m < ThreePlayerGame::kPlayers; ++m) {
        game->SendBeat(m, beat);
      }
      game->Pump();
    }

    // Player 2 tells players 0 and 1 that player 0's stream at beat 5 hashed
    // differently. That is noticed, but cannot pin anything on player 0.
    for (const int to : {0, 1}) {
      CMessage fakeAck = MakeMessage(EClientMsg::CLIMSG_Ack, Bytes{}.U8(0).I32(5).Raw(std::string(16, '\x11')).data);
      game->Deliver(to, 2, fakeAck);
      CClientManagerImpl* const manager = game->managers[to];
      EXPECT_TRUE(manager->mStreamCheck->Diverged());
      EXPECT_TRUE(manager->mStreamCheck->FirstDivergence().sender == 0);
      EXPECT_TRUE(manager->mStreamCheck->FirstDivergence().reporter == 2);
      EXPECT_FALSE(manager->mStreamCheck->ProvenAltered(0));
      EXPECT_FALSE(manager->OrdersAlteredFrom(0));
    }
  }

  void TestStreamCheckHonestGame()
  {
    // Left alive on purpose, as in the client tests.
    ThreePlayerGame* const game = new ThreePlayerGame();
    for (int beat = 1; beat <= 20; ++beat) {
      for (int m = 0; m < ThreePlayerGame::kPlayers; ++m) {
        game->SendBeat(m, beat);
      }
      game->Pump();
    }
    EXPECT_FALSE(game->AnyDiverged());
    for (const CClientManagerImpl* const manager : game->managers) {
      for (const CClientBase* const client : manager->mClients) {
        EXPECT_TRUE(client->mQueuedBeat == 20u);
      }
    }
  }

  void RunDifferentOrdersGame(
    const int checkMode
  )
  {
    net_CheckOrderStreams = checkMode;
    ThreePlayerGame* const game = new ThreePlayerGame();
    net_CheckOrderStreams = 1;
    for (int beat = 1; beat <= 5; ++beat) {
      for (int m = 0; m < ThreePlayerGame::kPlayers; ++m) {
        game->SendBeat(m, beat);
      }
      game->Pump();
    }
    EXPECT_FALSE(game->AnyDiverged());

    // Beat 6: player 0's checksum report reaches player 2 altered.
    net_DebugAlterOrdersTo = 2;
    game->SendBeat(0, 6);
    net_DebugAlterOrdersTo = -1;
    game->SendBeat(1, 6);
    game->SendBeat(2, 6);
    game->Pump();

    // Every player notices, and it names player 0's stream at beat 6. Only
    // mode 2 stops the game; by default a false report must not stop anything.
    for (CClientManagerImpl* const manager : game->managers) {
      EXPECT_TRUE(manager->mStreamCheck->Diverged());
      EXPECT_TRUE(manager->mStreamCheck->FirstDivergence().sender == 0);
      EXPECT_TRUE(manager->mStreamCheck->FirstDivergence().beat == 6u);
      EXPECT_TRUE(manager->mStreamCheck->StopsGame() == (checkMode >= 2));
    }

    // Only player 2, who got the altered report, has player 0's own word
    // against it: its desyncs against player 0 are withheld, nobody else's.
    EXPECT_TRUE(game->managers[2]->mStreamCheck->ProvenAltered(0));
    EXPECT_TRUE(game->managers[2]->OrdersAlteredFrom(0));
    EXPECT_FALSE(game->managers[2]->OrdersAlteredFrom(1));
    for (const int m : {0, 1}) {
      EXPECT_FALSE(game->managers[m]->mStreamCheck->ProvenAltered(0));
      EXPECT_FALSE(game->managers[m]->OrdersAlteredFrom(0));
    }
  }

  void TestStreamCheckReportsDifferentOrders()
  {
    RunDifferentOrdersGame(1);
  }

  void TestStreamCheckStopsOnDifferentOrders()
  {
    RunDifferentOrdersGame(2);
  }

  // --- Lua file access (what a lobby's map or mod can reach) -----------------------------

  // Runs `source` in `state` and returns its first result as a string, or
  // "error: ..." when it fails to load or run.
  std::string RunLua(
    LuaPlus::LuaState& state,
    const std::string& source
  )
  {
    lua_State* const L = state.GetCState();
    const int top = lua_gettop(L);
    std::string result;
    if (luaL_loadbuffer(L, source.data(), source.size(), "=test") != 0 || LuaCallProtected(L, 0, 1) != 0) {
      const char* const error = lua_tostring(L, -1);
      result = std::string("error: ") + (error != nullptr ? error : "?");
    } else {
      const char* const text = lua_tostring(L, -1);
      result = text != nullptr ? text : "(not a string)";
    }
    lua_settop(L, top);
    return result;
  }

  // A folder mounted at "/" with lua/ok.lua, and a file beside the folder,
  // outside the mount, that no game path may reach.
  struct MountedFolder
  {
    std::filesystem::path root;
    std::filesystem::path secret;
    CVFSImpl* vfs = nullptr;
    CVirtualFileSystem* previous = nullptr;

    MountedFolder()
    {
      root = std::filesystem::temp_directory_path() / ("scfa_vfs_test_" + std::to_string(::GetCurrentProcessId()));
      std::filesystem::create_directories(root / "game" / "lua" / "sub");
      WriteText(root / "game" / "lua" / "ok.lua", "return 'mounted'");
      secret = root / "secret.lua";
      WriteText(secret, "return 'outside'");

      fa::vector<SVFSMountPoint> mounts;
      mounts.push_back(SVFSMountPoint((root / "game").string().c_str(), "/"));
      vfs = new CVFSImpl(mounts, root);
      previous = DISK_ExchangeVFS(vfs);
      DISK_InvalidateFileLookups();
    }

    ~MountedFolder()
    {
      (void)DISK_ExchangeVFS(previous);
      delete vfs;
      DISK_InvalidateFileLookups();
      std::error_code ignored;
      std::filesystem::remove_all(root, ignored);
    }

    static void WriteText(
      const std::filesystem::path& path,
      const std::string& text
    )
    {
      std::FILE* const file = std::fopen(path.string().c_str(), "wb");
      if (file != nullptr) {
        std::fwrite(text.data(), 1, text.size(), file);
        std::fclose(file);
      }
    }

    bool Finds(
      const char* const path
    )
    {
      fa::string found;
      (void)vfs->FindFile(&found, path, nullptr);
      return !found.empty();
    }
  };

  void TestVfsStaysInsideMounts()
  {
    MountedFolder folder;
    EXPECT_TRUE(folder.Finds("/lua/ok.lua"));
    EXPECT_TRUE(folder.Finds("/lua/sub/../ok.lua"));
    EXPECT_TRUE(folder.Finds("/lua/./ok.lua"));
    EXPECT_FALSE(folder.Finds("/../secret.lua"));
    EXPECT_FALSE(folder.Finds("/lua/../../secret.lua"));
    EXPECT_FALSE(folder.Finds("/lua\\..\\..\\secret.lua"));
    EXPECT_FALSE(folder.vfs->GetFileInfo("/../secret.lua", nullptr));
    fa::vector<fa::string> listed;
    folder.vfs->EnumerateFiles("/../", "*.lua", false, &listed);
    EXPECT_TRUE(listed.empty());
  }

  void TestLuaFilesComeFromTheGame()
  {
    MountedFolder folder;
    std::string secretPath = folder.secret.string();
    std::replace(secretPath.begin(), secretPath.end(), '\\', '/');

    // A game state (opened without io) reads the mounted files only.
    LuaPlus::LuaState game(LuaPlus::LuaState::LIB_BASE);
    EXPECT_EQ(RunLua(game, "return dofile('/lua/ok.lua')"), "mounted");
    EXPECT_EQ(RunLua(game, "return tostring(loadfile('/../secret.lua'))"), "nil");
    EXPECT_EQ(RunLua(game, "return tostring(loadfile('" + secretPath + "'))"), "nil");
    EXPECT_EQ(RunLua(game, "return tostring(LuaDumpBinary)"), "nil");

    // The start-up state, which runs the user's own init file, keeps real paths.
    LuaPlus::LuaState startup(LuaPlus::LuaState::LIB_OSIO);
    EXPECT_EQ(RunLua(startup, "return dofile('" + secretPath + "')"), "outside");
  }

  void TestGameDataVersion()
  {
    // FAF's lua/version.lua as deployed (double quotes) and as in the source tree.
    const std::string deployed = "local GameType = \"FAF\"  -- The use of `'` instead of `\"` is **intentional**\n"
                                 "local Commit = \"2ae081b063aba82df3c679780f0ba8460e06a63e\"\n\n"
                                 "local Version = \"3835\"\n---@alias PATCH \"3835\"\n---@alias VERSION \"1.5.3835\"\n";
    EXPECT_EQ(SCFA_ParseLuaVersionFile(deployed), 3835);
    EXPECT_EQ(SCFA_ParseLuaVersionFile("local Version='3839'"), 3839);
    EXPECT_EQ(SCFA_ParseLuaVersionFile("local Version = \"38x9\""), 0);
    EXPECT_EQ(SCFA_ParseLuaVersionFile("local VersionText = \"3839\""), 0);
    EXPECT_EQ(SCFA_ParseLuaVersionFile("---@alias VERSION \"1.5.3839\""), 0);
    EXPECT_EQ(SCFA_ParseLuaVersionFile(""), 0);

    // Read from the mounted game data; without the file the session gets FAF's oldest patches.
    MountedFolder folder;
    EXPECT_EQ(SCFA_GetGameDataVersion(), kFafGameVersionOldestSupported);
    MountedFolder::WriteText(folder.root / "game" / "lua" / "version.lua", deployed + "local Version = \"9999\"\n");
    DISK_InvalidateFileLookups();
    EXPECT_EQ(SCFA_GetGameDataVersion(), 3835);
  }

  // Added in our engine implementation (experimental flow-field pathing): a launch's serialized ScenarioInfo says
  // whether the game plays with flow fields, in Options.FafFlowFieldPathing, and only `true` there turns it on.
  void TestFlowFieldLaunchStamp()
  {
    LuaPlus::LuaState& state = TestLuaState();
    const auto scenarioText = [&state](const int stamp) {
      LuaPlus::LuaObject scenario;
      scenario.AssignNewTable(&state, 0, 0);
      LuaPlus::LuaObject options;
      options.AssignNewTable(&state, 0, 0);
      options.SetString("Victory", "demoralization");
      if (stamp == 1) {
        options.SetBoolean(kScfaFlowFieldOption, true);
      } else if (stamp == 2) {
        options.SetBoolean(kScfaFlowFieldOption, false);
      } else if (stamp == 3) {
        options.SetString(kScfaFlowFieldOption, "true");
      }
      scenario.SetObject("Options", options);
      scenario.SetString("name", "Flow field test");
      const fa::string text = SCR_ToString(scenario);
      return std::string(text.c_str(), text.size());
    };

    EXPECT_FALSE(SCFA_LaunchHasFlowField(scenarioText(0)));
    EXPECT_TRUE(SCFA_LaunchHasFlowField(scenarioText(1)));
    EXPECT_FALSE(SCFA_LaunchHasFlowField(scenarioText(2)));
    EXPECT_FALSE(SCFA_LaunchHasFlowField(scenarioText(3)));
    EXPECT_FALSE(SCFA_LaunchHasFlowField(""));
    // The key's bytes outside Options (a map named after it) turn nothing on.
    EXPECT_FALSE(SCFA_LaunchHasFlowField(std::string("garbage ") + kScfaFlowFieldOption + " garbage"));
  }

  // Added in our engine implementation (instant assist): the lobby option's value key ('On') or true in
  // Options.FafInstantAssist turns it on; 'Off', false, a missing key or the key outside Options leave it off.
  void TestInstantAssistLaunchOption()
  {
    LuaPlus::LuaState& state = TestLuaState();
    const auto scenarioText = [&state](const auto& set) {
      LuaPlus::LuaObject scenario;
      scenario.AssignNewTable(&state, 0, 0);
      LuaPlus::LuaObject options;
      options.AssignNewTable(&state, 0, 0);
      options.SetString("Victory", "demoralization");
      set(options);
      scenario.SetObject("Options", options);
      const fa::string text = SCR_ToString(scenario);
      return std::string(text.c_str(), text.size());
    };
    const char* const key = kScfaInstantAssistOption;
    EXPECT_TRUE(SCFA_LaunchOptionOn(
      scenarioText([key](auto& o) {
      o.SetString(key, "On");
    }),
      key
    ));
    EXPECT_TRUE(SCFA_LaunchOptionOn(
      scenarioText([key](auto& o) {
      o.SetString(key, "true");
    }),
      key
    ));
    EXPECT_TRUE(SCFA_LaunchOptionOn(
      scenarioText([key](auto& o) {
      o.SetBoolean(key, true);
    }),
      key
    ));
    EXPECT_FALSE(SCFA_LaunchOptionOn(
      scenarioText([key](auto& o) {
      o.SetString(key, "Off");
    }),
      key
    ));
    EXPECT_FALSE(SCFA_LaunchOptionOn(
      scenarioText([key](auto& o) {
      o.SetBoolean(key, false);
    }),
      key
    ));
    EXPECT_FALSE(SCFA_LaunchOptionOn(scenarioText([](auto&) {}), key));
    EXPECT_FALSE(SCFA_LaunchOptionOn("", key));
    EXPECT_FALSE(SCFA_LaunchOptionOn(std::string("garbage ") + key + " On garbage", key));
  }

  // Added in our engine implementation (player handicap): a session has the income bonuses its launch names while the
  // lobby option is on, whole percents up to the largest one; the next session starts without them.
  void TestResourceBonusLaunchOption()
  {
    const SScfaSessionState saved = SCFA_SaveSessionState();
    LuaPlus::LuaState& state = TestLuaState();
    const auto launch = [&state](const char* const on, const bool record) {
      LuaPlus::LuaObject scenario;
      scenario.AssignNewTable(&state, 0, 0);
      LuaPlus::LuaObject options;
      options.AssignNewTable(&state, 0, 0);
      options.SetString(kScfaHandicapOption, on);
      LuaPlus::LuaObject bonuses;
      bonuses.AssignNewTable(&state, 0, 0);
      bonuses.SetNumber("Weaker", 30.0);
      bonuses.SetNumber("Fraction", 20.9);
      bonuses.SetNumber("Huge", 1.0e30);
      bonuses.SetNumber("Negative", -50.0);
      bonuses.SetString("Text", "lots");
      options.SetObject(kScfaResourceBonusOption, bonuses);
      if (record) {
        SCFA_RecordSimFixes(options);
      }
      scenario.SetObject("Options", options);
      const fa::string text = SCR_ToString(scenario);
      return std::string(text.c_str(), text.size());
    };
    const std::uint32_t bit = 1u << static_cast<std::uint32_t>(EScfaSimFix::ResourceBonus);
    for (const bool record : {false, true}) {
      SCFA_BeginSession(false, launch("On", record));
      EXPECT_NE(gScfaSessionSimFixes & bit, 0u);
      EXPECT_EQ(SCFA_SessionResourceBonus("Weaker"), 30);
      EXPECT_EQ(SCFA_SessionResourceBonus("Fraction"), 20);
      EXPECT_EQ(SCFA_SessionResourceBonus("Huge"), kScfaResourceBonusMax);
      EXPECT_EQ(SCFA_SessionResourceBonus("Negative"), 0);
      EXPECT_EQ(SCFA_SessionResourceBonus("Text"), 0);
      EXPECT_EQ(SCFA_SessionResourceBonus("Someone else"), 0);
      EXPECT_EQ(SCFA_SessionResourceBonus(""), 0);

      SCFA_BeginSession(false, launch("Off", record));
      EXPECT_EQ(gScfaSessionSimFixes & bit, 0u);
      EXPECT_EQ(SCFA_SessionResourceBonus("Weaker"), 0);
    }
    SCFA_BeginSession(false, launch("On", true));
    SCFA_BeginSession(false, "");
    EXPECT_EQ(SCFA_SessionResourceBonus("Weaker"), 0);
    SCFA_RestoreSessionState(saved);
  }

  // Added in our engine implementation (#712): a launch names the sim fixes its game plays with
  // (Options.ScfaSimFixes); a session with that record plays with exactly those, whatever its game version.
  void TestSimFixRecord()
  {
    const auto bit = [](const EScfaSimFix fix) {
      return 1u << static_cast<std::uint32_t>(fix);
    };
    EXPECT_EQ(SCFA_SimFixNames(0u), "");
    EXPECT_EQ(
      SCFA_SimFixNames(bit(EScfaSimFix::AimLeadOncePerTick) | bit(EScfaSimFix::InstantAssist)),
      "AimLeadOncePerTick,InstantAssist"
    );
    std::string unknown;
    EXPECT_EQ(
      SCFA_ParseSimFixNames(" AimLeadOncePerTick , InstantAssist", unknown),
      bit(EScfaSimFix::AimLeadOncePerTick) | bit(EScfaSimFix::InstantAssist)
    );
    EXPECT_EQ(unknown, "");
    EXPECT_EQ(SCFA_ParseSimFixNames("ShieldRepair,FutureFix,,Bogus", unknown), bit(EScfaSimFix::ShieldRepair));
    EXPECT_EQ(unknown, "FutureFix,Bogus");
    // The eleventh fix: a record with it names it, so another build plays the game with each weapon's fire lock.
    EXPECT_EQ(SCFA_SimFixNames(bit(EScfaSimFix::PerWeaponBusy)), "PerWeaponBusy");
    EXPECT_EQ(SCFA_SimFixNames(bit(EScfaSimFix::SiloLoadsWhilePaused)), "SiloLoadsWhilePaused");
    std::string unknownAlone;
    EXPECT_EQ(SCFA_ParseSimFixNames("PerWeaponBusy", unknownAlone), bit(EScfaSimFix::PerWeaponBusy));
    EXPECT_EQ(unknownAlone, "");

    const SScfaSessionState saved = SCFA_SaveSessionState();
    LuaPlus::LuaState& state = TestLuaState();
    const auto scenarioText = [&state](const auto& set) {
      LuaPlus::LuaObject scenario;
      scenario.AssignNewTable(&state, 0, 0);
      LuaPlus::LuaObject options;
      options.AssignNewTable(&state, 0, 0);
      options.SetString("Victory", "demoralization");
      set(options);
      scenario.SetObject("Options", options);
      const fa::string text = SCR_ToString(scenario);
      return std::string(text.c_str(), text.size());
    };

    // A replay without the record takes its fixes from its recorded version; with it, from the record alone.
    SCFA_SetReplayGameVersion(3836);
    SCFA_BeginSession(true, scenarioText([](auto&) {}));
    EXPECT_EQ(
      gScfaSessionSimFixes, bit(EScfaSimFix::AimLeadOncePerTick) | bit(EScfaSimFix::TargetPointCollisionCentre)
    );
    SCFA_BeginSession(true, scenarioText([](auto& o) {
      o.SetString(kScfaSimFixesOption, "ShieldRepair");
    }));
    EXPECT_EQ(gScfaSessionSimFixes, bit(EScfaSimFix::ShieldRepair));
    SCFA_SetReplayGameVersion(3841);
    SCFA_BeginSession(true, scenarioText([](auto& o) {
      o.SetString(kScfaSimFixesOption, "");
    }));
    EXPECT_EQ(gScfaSessionSimFixes, 0u);

    // What a launch needs and this build doesn't have: headless refuses such a recording (issue #1173).
    EXPECT_EQ(SCFA_MissingSimFixes(""), "");
    EXPECT_EQ(SCFA_MissingSimFixes(scenarioText([](auto&) {})), "");
    EXPECT_EQ(
      SCFA_MissingSimFixes(scenarioText([](auto& o) {
      o.SetString(kScfaSimFixesOption, "ShieldRepair,FutureFix,InstantAssist,Bogus");
    })),
      "FutureFix,Bogus"
    );
    const char* const flowField = SCFA_FlowFieldBuilt() ? "" : "FlowFieldPathing";
    EXPECT_EQ(
      SCFA_MissingSimFixes(scenarioText([](auto& o) {
      o.SetBoolean(kScfaFlowFieldOption, true);
    })),
      flowField
    );
    EXPECT_EQ(
      SCFA_MissingSimFixes(scenarioText([](auto& o) {
      o.SetString(kScfaSimFixesOption, "FlowFieldPathing");
    })),
      flowField
    );

    // A new game records what it plays with: its version's fixes and its options' own; a session that loads that
    // launch again (a save, a rejoin) plays with the record, whatever this client's version is by then.
    CON_Execute("sim_FafGameVersion 3840");
    std::string recorded;
    const std::string launch = scenarioText([&recorded](auto& o) {
      o.SetString(kScfaInstantAssistOption, "On");
      SCFA_RecordSimFixes(o);
      recorded = o[kScfaSimFixesOption].GetString();
    });
    CON_Execute("sim_FafGameVersion 0");
    EXPECT_EQ(
      recorded,
      "AimLeadOncePerTick,TargetPointCollisionCentre,ProjectileImpactBelowZero,RefuelUndockAboveMaxHealth,ShieldRepair,"
      "InstantAssist,SiloLoadsWhilePaused,UnitRuleFixes,OrderChecks"
    );
    // A lobby leaves out the fix that a player's build doesn't have, and only that one.
    std::string withoutUnitRules;
    (void)scenarioText([&withoutUnitRules, &bit](auto& o) {
      SCFA_RecordSimFixes(o, bit(EScfaSimFix::UnitRuleFixes));
      withoutUnitRules = o[kScfaSimFixesOption].GetString();
    });
    EXPECT_EQ(withoutUnitRules.find("UnitRuleFixes"), std::string::npos);
    EXPECT_NE(withoutUnitRules.find("SiloLoadsWhilePaused"), std::string::npos);
    SCFA_BeginSession(false, launch);
    EXPECT_EQ(SCFA_SimFixNames(gScfaSessionSimFixes), recorded);

    // Put back after another sim ran in between, with the income bonuses of its player handicap.
    const auto bonus = [](const float percent) {
      return [percent](auto& o) {
        o.SetString(kScfaHandicapOption, "On");
        LuaPlus::LuaObject bonuses;
        bonuses.AssignNewTable(&TestLuaState(), 0, 0);
        bonuses.SetNumber("Weak", percent);
        o.SetObject(kScfaResourceBonusOption, bonuses);
      };
    };
    SCFA_BeginSession(false, scenarioText(bonus(30.0f)));
    const SScfaSessionState handicapped = SCFA_SaveSessionState();
    SCFA_BeginSession(false, launch);
    EXPECT_EQ(SCFA_SessionResourceBonus("Weak"), 0);
    SCFA_RestoreSessionState(handicapped);
    EXPECT_EQ(SCFA_SessionResourceBonus("Weak"), 30);

    // A switch still forces its fix over the record, as it does over the version.
    CON_Execute("sim_FixShieldRepair 0");
    SCFA_BeginSession(false, launch);
    CON_Execute("sim_FixShieldRepair -1");
    EXPECT_EQ(gScfaSessionSimFixes & bit(EScfaSimFix::ShieldRepair), 0u);
    EXPECT_NE(gScfaSessionSimFixes & bit(EScfaSimFix::InstantAssist), 0u);

    SCFA_RestoreSessionState(saved);
  }

  void TestLuaCompiledChunksRefused()
  {
    LuaPlus::LuaState& state = TestLuaState();
    const bool previous = lua_AllowPrecompiledChunks;
    const std::string load =
      "local f, err = loadstring(string.char(27) .. 'Lua' .. string.rep('x', 32)) return tostring(err)";
    lua_AllowPrecompiledChunks = false;
    const std::string refused = RunLua(state, load);

    // Switched on, the chunk reaches the undumper (which rejects this junk).
    lua_AllowPrecompiledChunks = true;
    const std::string allowed = RunLua(state, load);
    lua_AllowPrecompiledChunks = previous;
    EXPECT_TRUE(refused.contains("compiled Lua chunks are not loaded"));
    EXPECT_EQ(allowed.find("compiled Lua chunks are not loaded"), std::string::npos);
    EXPECT_TRUE(allowed != "nil");
  }

  // --- Replay files ------------------------------------------------------------------------

  void TestReplayDamagedHeaderRefused()
  {
    // A replay header as VCR_CreateReplay writes it, up to the init seed.
    const auto lengthPrefixed = [](const std::string& s) {
      return Bytes{}.U32(static_cast<std::uint32_t>(s.size())).Raw(s).data;
    };
    const std::string preamble = Bytes{}
                                   .Str("Supreme Commander v1.50.3835")
                                   .Str("\r\n")
                                   .Raw("Replay v1.9\r\n")
                                   .Str("/maps/x/x.scmap")
                                   .Str("\r\n\x1a")
                                   .data;
    const auto makeHeader = [&](const std::string& mods, const std::string& scenario, const std::string& army) {
      return Bytes{}
        .Raw(preamble)
        .Raw(lengthPrefixed(mods))
        .Raw(lengthPrefixed(scenario))
        .U8(1)
        .Str("player")
        .I32(0)
        .U8(0)
        .U8(1)
        .Raw(lengthPrefixed(army))
        .U8(0)
        .U8(0xFF)
        .data;
    };
    const std::string goodMods = LuaTable(std::string{});
    const std::string goodScenario = LuaTable(LuaString("name") + LuaString("x"));
    const std::string goodArmy = LuaTable(LuaString("PlayerName") + LuaString("p"));
    const std::string header = makeHeader(goodMods, goodScenario, goodArmy);

    char directory[MAX_PATH]{};
    GetTempPathA(MAX_PATH, directory);
    const std::string path = std::string(directory) + "scfa_net_tests_replay.scfareplay";

    int refused = 0;
    int tried = 0;
    const auto tryHeader = [&](const std::string& bytes) {
      if (FILE* const file = std::fopen(path.c_str(), "wb")) {
        std::fwrite(bytes.data(), 1, bytes.size(), file);
        std::fclose(file);
      }
      ++tried;
      // Refused, and with a reason the player can be shown.
      fa::string reason;
      if (VCR_SetupReplaySession(path.c_str(), &reason).get() == nullptr && !reason.empty()) {
        ++refused;
      }
    };

    // Cut anywhere before the init seed is complete.
    for (std::size_t length = 0; length < header.size() + 4; ++length) {
      tryHeader((header + Bytes{}.I32(1234).data).substr(0, length));
    }
    // A length prefix that does not fit (negative as the reader takes it).
    tryHeader(preamble + Bytes{}.U32(0xFFFFFFF0u).data);
    // A complete header whose game settings do not decode: the session would
    // fail on them later, where nothing catches it.
    const std::string seed = Bytes{}.I32(1234).data;
    const std::string nilValue = LuaTable(LuaString("k") + LuaNil());
    tryHeader(makeHeader(nilValue, goodScenario, goodArmy) + seed);
    tryHeader(makeHeader(goodMods, nilValue, goodArmy) + seed);
    tryHeader(makeHeader(goodMods, goodScenario, nilValue) + seed);
    tryHeader(makeHeader(goodMods, std::string{}, goodArmy) + seed);

    std::remove(path.c_str());
    EXPECT_TRUE(tried > 0 && refused == tried);
  }

  // Issue #535: a game watched live is simulated on the watcher's own game data, so a live stream recorded on another
  // FAF game version is refused before loading, naming both versions; a replay file is not refused for it.
  void TestLiveStreamOtherGameDataRefused()
  {
    EXPECT_TRUE(SCFA_IsLiveReplayStream("gpgnet://127.0.0.1:27051/watch-token"));
    EXPECT_TRUE(SCFA_IsLiveReplayStream("GPGNet://host/x"));
    EXPECT_FALSE(SCFA_IsLiveReplayStream("gpgnet:"));
    EXPECT_FALSE(SCFA_IsLiveReplayStream("C:\\replays\\game.scfareplay"));
    EXPECT_FALSE(SCFA_IsLiveReplayStream(""));
    EXPECT_TRUE(SCFA_LiveStreamDataMismatch(3841, 3841).empty());
    const std::string mismatch = SCFA_LiveStreamDataMismatch(3835, 3841);
    EXPECT_NE(mismatch.find("version 3835"), std::string::npos);
    EXPECT_NE(mismatch.find("version 3841"), std::string::npos);

    const auto lengthPrefixed = [](const std::string& s) {
      return Bytes{}.U32(static_cast<std::uint32_t>(s.size())).Raw(s).data;
    };
    const auto header = [&](const std::string& banner) {
      return Bytes{}
        .Str(banner.c_str())
        .Str("\r\n")
        .Raw("Replay v1.9\r\n")
        .Str("/maps/x/x.scmap")
        .Str("\r\n\x1a")
        .Raw(lengthPrefixed(LuaTable(std::string{})))
        .Raw(lengthPrefixed(LuaTable(LuaString("name") + LuaString("x"))))
        .U8(1)
        .Str("player")
        .I32(0)
        .U8(0)
        .U8(1)
        .Raw(lengthPrefixed(LuaTable(LuaString("PlayerName") + LuaString("p"))))
        .U8(0)
        .U8(0xFF)
        .I32(1234)
        .data;
    };
    const auto refusal = [](const std::string& bytes, const char* name) {
      fa::string reason;
      const fa::auto_ptr<SWldSessionInfo> session = VCR_SetupReplaySessionFromStream(
        std::make_unique<scfa::MemBufferStream>(scfa::CopyMemBuffer(bytes.data(), bytes.size())), name, &reason, nullptr
      );
      return session.get() == nullptr ? std::string(reason.c_str()) : std::string{};
    };
    const auto refusedForData = [](const std::string& reason) {
      return reason.find("this game's data is version") != std::string::npos;
    };

    // Mounted data without lua/version.lua is the oldest version, 3835.
    MountedFolder folder;
    ASSERT_EQ(SCFA_GetGameDataVersion(), 3835);
    const std::string newer = header("Supreme Commander v1.50.3841");
    const std::string same = header("Supreme Commander v1.50.3835");
    const std::string live = refusal(newer, "gpgnet://127.0.0.1:27051/watch-token");
    EXPECT_TRUE(refusedForData(live));
    EXPECT_NE(live.find("version 3841"), std::string::npos);
    EXPECT_NE(live.find("version 3835"), std::string::npos);
    EXPECT_FALSE(refusedForData(refusal(same, "gpgnet://127.0.0.1:27051/watch-token")));
    EXPECT_FALSE(refusedForData(refusal(newer, "game.scfareplay")));

    // The launcher's Replays page leaves rep_PlayAnyVersion on; it doesn't let a live stream on other data in.
    CON_Execute("rep_PlayAnyVersion true");
    EXPECT_TRUE(refusedForData(refusal(newer, "gpgnet://127.0.0.1:27051/watch-token")));
    CON_Execute("rep_PlayAnyVersion false");

    // A FAF release newer than this engine's patches, as the FAF client runs it after a release that changes only Lua:
    // its replay files, and its live games watched on that release's data, are not refused for the version.
    const std::string versionRefusal = "this game plays replays of FAF game versions";
    const int beyondLatest = kFafGameVersionLatest + 1;
    const std::string beyond = header("Supreme Commander v1.50." + std::to_string(beyondLatest));
    EXPECT_EQ(refusal(beyond, "game.scfareplay").find(versionRefusal), std::string::npos);
    EXPECT_NE(
      refusal(header("Supreme Commander v1.50.3834"), "game.scfareplay").find(versionRefusal), std::string::npos
    );

    // FAF's .fafreplay (a JSON header line, then the compressed replay) isn't quoted whole as the version it names.
    const std::string fafFile =
      std::string(R"({"featured_mod":"faf","uid":28279669,"compression":"zstd","version":2})") + "\n\x28\xb5\x2f\xfd" +
      std::string(1, '\0');
    const std::string notReplay = refusal(fafFile, "28279669.fafreplay");
    EXPECT_NE(notReplay.find("names no game version"), std::string::npos);
    EXPECT_EQ(notReplay.find("featured_mod"), std::string::npos);
    MountedFolder::WriteText(
      folder.root / "game" / "lua" / "version.lua", "local Version = \"" + std::to_string(beyondLatest) + "\"\n"
    );
    DISK_InvalidateFileLookups();
    ASSERT_EQ(SCFA_GetGameDataVersion(), beyondLatest);
    const std::string liveBeyond = refusal(beyond, "gpgnet://127.0.0.1:27051/watch-token");
    EXPECT_FALSE(refusedForData(liveBeyond));
    EXPECT_EQ(liveBeyond.find(versionRefusal), std::string::npos);
    SCFA_SetReplayGameVersion(0);
  }

} // namespace

TEST(
  Existing_NetRobustness,
  LuaValidValues
)
{
  TestLuaValidValues();
}
TEST(
  Existing_NetRobustness,
  VfsStaysInsideMounts
)
{
  TestVfsStaysInsideMounts();
}
TEST(
  Existing_NetRobustness,
  LuaFilesComeFromTheGame
)
{
  TestLuaFilesComeFromTheGame();
}
TEST(
  Existing_NetRobustness,
  LuaCompiledChunksRefused
)
{
  TestLuaCompiledChunksRefused();
}
TEST(
  Existing_NetRobustness,
  GameDataVersion
)
{
  TestGameDataVersion();
}
TEST(
  Existing_NetRobustness,
  FlowFieldLaunchStamp
)
{
  TestFlowFieldLaunchStamp();
}
TEST(
  Existing_NetRobustness,
  InstantAssistLaunchOption
)
{
  TestInstantAssistLaunchOption();
}
TEST(
  Existing_NetRobustness,
  ResourceBonusLaunchOption
)
{
  TestResourceBonusLaunchOption();
}
TEST(
  Existing_NetRobustness,
  SimFixRecord
)
{
  TestSimFixRecord();
}
TEST(
  Existing_NetRobustness,
  LuaNestingLimit
)
{
  TestLuaNestingLimit();
}
TEST(
  Existing_NetRobustness,
  LuaDeepFieldKeepsSiblings
)
{
  TestLuaDeepFieldKeepsSiblings();
}
TEST(
  Existing_NetRobustness,
  LuaLobbyRelayDepth
)
{
  TestLuaLobbyRelayDepth();
}
TEST(
  Existing_NetRobustness,
  LuaLocalDecodeHasNoNestingLimit
)
{
  TestLuaLocalDecodeHasNoNestingLimit();
}
TEST(
  Existing_NetRobustness,
  LuaMalformedTables
)
{
  TestLuaMalformedTables();
}
TEST(
  Existing_NetRobustness,
  LuaEncoderLeavesOutWhatItCannotCarry
)
{
  TestLuaEncoderLeavesOutWhatItCannotCarry();
}
TEST(
  Existing_NetRobustness,
  LuaEncoderStopsAtCycles
)
{
  TestLuaEncoderStopsAtCycles();
}
TEST(
  Existing_NetRobustness,
  LuaEncoderDepthLimit
)
{
  TestLuaEncoderDepthLimit();
}
TEST(
  Existing_NetRobustness,
  LuaEncoderValidDataUnchanged
)
{
  TestLuaEncoderValidDataUnchanged();
}
TEST(
  Existing_NetRobustness,
  MessageFraming
)
{
  TestMessageFraming();
}
TEST(
  Existing_NetRobustness,
  DecoderEmptyPayloads
)
{
  TestDecoderEmptyPayloads();
}
TEST(
  Existing_NetRobustness,
  DecoderTruncation
)
{
  TestDecoderTruncation();
}
TEST(
  Existing_NetRobustness,
  DecoderCounts
)
{
  TestDecoderCounts();
}
TEST(
  Existing_NetRobustness,
  DecoderLuaPayloads
)
{
  TestDecoderLuaPayloads();
}
TEST(
  Existing_NetRobustness,
  DecoderValidCommand
)
{
  TestDecoderValidCommand();
}
TEST(
  Existing_NetRobustness,
  ClientShortMessages
)
{
  TestClientShortMessages();
}
TEST(
  Existing_NetRobustness,
  ClientSpeedRequests
)
{
  TestClientSpeedRequests();
}
TEST(
  Existing_NetRobustness,
  ClientEndGameFromPeerIgnored
)
{
  TestClientEndGameFromPeerIgnored();
}
TEST(
  Existing_NetRobustness,
  ScoreAfterDisconnect
)
{
  TestScoreAfterDisconnect();
}
TEST(
  Existing_NetRobustness,
  ViewerEndGameReachesTheSim
)
{
  TestViewerEndGameReachesTheSim();
}
TEST(
  Replay,
  ADamagedOneEndsWhereTheDamageIs
)
{
  TestDamagedReplayEnds();
}
TEST(
  Rejoin,
  CandidateGoesWithItsManager
)
{
  TestRejoinCandidateGoesWithItsManager();
}
TEST(
  Rejoin,
  ReportsAreChecked
)
{
  TestRejoinReportsAreChecked();
}
TEST(
  Existing_NetRobustness,
  LobbyJoinHandshake
)
{
  TestLobbyJoinHandshake();
}
TEST(
  Existing_NetRobustness,
  LobbyTruncatedMessages
)
{
  TestLobbyTruncatedMessages();
}
TEST(
  Existing_NetRobustness,
  LobbyHostMessages
)
{
  TestLobbyHostMessages();
}
TEST(
  Existing_NetRobustness,
  RoomScriptData
)
{
  TestLobbyScriptData();
}
TEST(
  Existing_NetRobustness,
  LobbyPeerEvents
)
{
  TestLobbyPeerEvents();
}
TEST(
  Lobby,
  LetsGoOfItsConnectionsBeforeDestroyingTheConnector
)
{
  TestLobbyLetsGoOfItsConnectionsBeforeDestroyingTheConnector();
}
TEST(
  Lobby,
  CanEndInItsOwnPull
)
{
  TestLobbyCanEndInItsOwnPull();
}
#if SCFA_SERVER_MODE
TEST(
  Lobby,
  TheHostTellsTheServerItsMap
)
{
  TestLobbyHostTellsTheServerItsMap();
}
#endif
TEST(
  Existing_NetRobustness,
  ReplayDamagedHeaderRefused
)
{
  TestReplayDamagedHeaderRefused();
}
TEST(
  Existing_NetRobustness,
  LiveStreamOtherGameDataRefused
)
{
  TestLiveStreamOtherGameDataRefused();
}
TEST(
  Existing_NetRobustness,
  Sha256Vectors
)
{
  TestSha256Vectors();
}
TEST(
  Existing_NetRobustness,
  StreamCheckReports
)
{
  TestStreamCheckReports();
}
TEST(
  Existing_NetRobustness,
  StreamCheckHonestGame
)
{
  TestStreamCheckHonestGame();
}
TEST(
  Existing_NetRobustness,
  StreamCheckLagAndReordering
)
{
  TestStreamCheckLagAndReordering();
}
TEST(
  Existing_NetRobustness,
  EveryPlayerHasAFeatureOrNone
)
{
  TestEveryPlayerHasAFeatureOrNone();
}
TEST(
  Existing_NetRobustness,
  StreamCheckFalseReportProvesNothing
)
{
  TestStreamCheckFalseReportProvesNothing();
}
TEST(
  Existing_NetRobustness,
  StreamCheckReportsDifferentOrders
)
{
  TestStreamCheckReportsDifferentOrders();
}
TEST(
  Existing_NetRobustness,
  StreamCheckStopsOnDifferentOrders
)
{
  TestStreamCheckStopsOnDifferentOrders();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitWindow
)
{
  TestNetworkWaitWindow();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitGameTotals
)
{
  TestNetworkWaitGameTotals();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitSnapshot
)
{
  NetworkWaitTracker tracker;
  constexpr auto lastPeer = std::uint64_t{1} << 63;
  tracker.Observe(0, true, lastPeer | 1);
  tracker.Observe(1, true, lastPeer);
  tracker.Observe(2, true, lastPeer | 1);
  const auto sample = tracker.Totals();
  tracker.Observe(3, false, 0);
  EXPECT_EQ(sample.activeSeconds, 2);
  EXPECT_EQ(sample.episodes[0], 1u);
  EXPECT_EQ(sample.episodes[63], 0u);
  EXPECT_EQ(sample.peerSeconds[63], 2);
  EXPECT_EQ(tracker.Totals().peerSeconds[0], 2);
  EXPECT_EQ(tracker.Totals().episodes[0], 2u);
  EXPECT_EQ(tracker.Totals().episodes[63], 1u);
  EXPECT_EQ(tracker.Totals().peerSeconds[63], 3);
  tracker.Observe(1, true, 0);
  EXPECT_EQ(tracker.Totals().activeSeconds, 0);
  EXPECT_EQ(tracker.Totals().episodes[63], 0u);
}
TEST(
  Existing_NetRobustness,
  NetworkWaitWriterDrainsLatestRows
)
{
  std::vector<NetworkWaitRow> written;
  std::promise<void> started, release;
  auto ready = started.get_future();
  auto resume = release.get_future();
  {
    NetworkWaitWriter writer([&](const NetworkWaitRow& row) {
      if (written.empty()) {
        started.set_value();
        (void)resume.wait_for(std::chrono::seconds(5));
      }
      written.push_back(row);
    });
    NetworkWaitRow sample;
    sample.game.id = "first";
    sample.totals.activeSeconds = 60;
    writer.Queue(sample);
    ASSERT_EQ(ready.wait_for(std::chrono::seconds(5)), std::future_status::ready);
    // While the first write is blocked, replace two samples with the final one.
    sample.totals.activeSeconds = 120;
    writer.Queue(sample);
    sample.totals.activeSeconds = 180;
    writer.Queue(sample);
    sample.totals.activeSeconds = 181;
    sample.ended = true;
    writer.Queue(sample);
    for (std::size_t i = 1; i < NetworkWaitWriter::kMaxPending; ++i) {
      sample.game.id = std::to_string(i);
      writer.Queue(sample);
    }
    sample.game.id = "overflow";
    sample.ended = false;
    writer.Queue(sample);
    release.set_value();
    sample.ended = true;
    writer.Queue(sample);
  }
  ASSERT_EQ(written.size(), NetworkWaitWriter::kMaxPending + 2);
  EXPECT_FALSE(written.front().ended);
  EXPECT_EQ(written.front().totals.activeSeconds, 60);
  EXPECT_EQ(written[1].game.id, "first");
  EXPECT_EQ(written[1].totals.activeSeconds, 181);
  EXPECT_EQ(written.back().game.id, "overflow");
  for (std::size_t i = 1; i < written.size(); ++i) {
    EXPECT_TRUE(written[i].ended);
  }
}
TEST(
  Existing_NetRobustness,
  NetworkWaitCsvKeepsOtherGames
)
{
  const auto path =
    (std::filesystem::temp_directory_path() / ("scfa_wait_test_" + std::to_string(::GetCurrentProcessId()) + ".csv"))
      .string();
  {
    std::ofstream old(path, std::ios::binary);
    old << "game_id,started,last_updated,status,minutes_played,worst_player,worst_wait_percent,all_players_wait_"
           "percent\r\n"
        << "\"legacy\",start,end,ended,1.0,,,";
  }
  NetworkWaitRow row;
  row.game.id = "current";
  row.game.names[1] = "P\"1";
  row.game.ownerIds[1] = 17;
  row.totals.activeSeconds = 60;
  row.totals.peerSeconds[1] = 3;
  row.totals.episodes[1] = 2;
  WriteNetworkWaitCsv(path, row);
  row.ended = true;
  row.totals.activeSeconds = 120;
  WriteNetworkWaitCsv(path, row);
  {
    std::ifstream in(path, std::ios::binary);
    std::string line;
    EXPECT_TRUE(std::getline(in, line) && line.ends_with("player_ids\r"));
    EXPECT_TRUE(std::getline(in, line));
    EXPECT_EQ(line, "\"legacy\",start,end,ended,1.0,,,,,,,\r");
    EXPECT_TRUE(std::getline(in, line));
    EXPECT_TRUE(line.starts_with("\"current\",\"\",\"\",ended,2.0,\"P\"\"1\",2.50,"));
    EXPECT_TRUE(line.ends_with("\"P\"\"1 2\",\"P\"\"1 1500.000000\",\"P\"\"1 17\"\r"));
    EXPECT_FALSE(std::getline(in, line));
  }
#ifdef _WIN32
  // Two engine instances can update the same file. Neither should drop the other game's row.
  const auto update = [&](const char* name) {
    auto sample = row;
    sample.game.id = name;
    for (int i = 0; i < 4; ++i) {
      WriteNetworkWaitCsv(path, sample);
    }
  };
  std::thread first(update, "first");
  std::thread second(update, "second");
  first.join();
  second.join();
  {
    std::ifstream in(path, std::ios::binary);
    const std::string contents((std::istreambuf_iterator<char>(in)), {});
    EXPECT_NE(contents.find("\"first\","), std::string::npos);
    EXPECT_NE(contents.find("\"second\","), std::string::npos);
  }
#endif
  std::remove(path.c_str());
}
TEST(
  Existing_NetRobustness,
  NetworkWaitDemand
)
{
  TestNetworkWaitDemand();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitBlame
)
{
  TestNetworkWaitBlame();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitSharedStall
)
{
  TestNetworkWaitSharedStall();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitLateSender
)
{
  TestNetworkWaitLateSender();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitOwnUpload
)
{
  TestNetworkWaitOwnUpload();
}
TEST(
  Existing_NetRobustness,
  NetworkWaitSkips
)
{
  TestNetworkWaitSkips();
}
