// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "scfa/core/containers/FastVector.h"
#include "scfa/core/streams/BinaryReader.h"
#include "scfa/core/streams/Stream.h"
#include "legacy/containers/AutoPtr.h"
#include "moho/command/ICommandSink.h"
#include "moho/net/IMessageReceiver.h"

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

namespace moho
{
  class RRuleGameRules;
  enum class ECmdStreamOp : std::uint8_t;
  struct SSTITarget;
  struct SSTICommandIssueData;
  struct SOCellPos;

  /**
   * Command-stream decoder that receives wire messages and forwards decoded
   * payloads to `ICommandSink`.
   */
  class CDecoder final : public IMessageReceiver
  {
  public:
    /**
     * Initializes receiver links, steals optional stream ownership, and stores
     * sink/rules/lua decode dependencies.
     */
    CDecoder(
      ICommandSink* sink,
      fa::auto_ptr<scfa::Stream>& stream,
      RRuleGameRules* rules,
      LuaPlus::LuaState* luaState
    );

    /**
     * Destroys `mStream` (the recording stream, if any) as an ordinary member
     * and unlinks the receiver from its dispatcher. The body is empty.
     */
    ~CDecoder();

    /**
     * Appends incoming wire bytes into owned stream (if present) and dispatches
     * decode by opcode.
     */
    void ReceiveMessage(CMessage* message, CMessageDispatcher* dispatcher) override;

    /**
     * Added in our engine implementation (plan WP11.1): a function every decoder calls with
     * each message it receives, before decoding it, on the thread that decodes it.
     * headless's command round trip (server mode) and `--bot-obs` (every build) use it;
     * null (the default) is none.
     */
    using MessageObserver = void (*)(const CMessage& message, void* context);
    static void SetMessageObserver(MessageObserver observer, void* context) noexcept;

  private:
    /**
     * Builds a read-only message stream view and dispatches command-opcode decode.
     */
    void DecodeMessage(const CMessage& message);

    /**
     * Added in our engine implementation: the opcode switch of `DecodeMessage`,
     * which drops a command whose decode fails.
     */
    void DecodeOpcode(ECmdStreamOp opcode, scfa::BinaryReader& reader);

    void DecodeAdvance(scfa::BinaryReader& reader);
    void DecodeSetCommandSource(scfa::BinaryReader& reader);
    /**
     * Forwards `CMDST_CommandSourceTerminated` directly to the configured
     * command sink.
     */
    void DecodeCommandSourceTerminated(scfa::BinaryReader& reader);
    void DecodeVerifyChecksum(scfa::BinaryReader& reader);
    /**
     * Forwards `CMDST_RequestPause` directly to the configured command sink.
     */
    void DecodeRequestPause(scfa::BinaryReader& reader);
    /**
     * Forwards `CMDST_Resume` directly to the configured command sink.
     */
    void DecodeResume(scfa::BinaryReader& reader);
    /**
     * Forwards `CMDST_SingleStep` directly to the configured command sink.
     */
    void DecodeSingleStep(scfa::BinaryReader& reader);
    void DecodeCreateUnit(scfa::BinaryReader& reader);
    void DecodeCreateProp(scfa::BinaryReader& reader);
    void DecodeDestroyEntity(scfa::BinaryReader& reader);
    void DecodeWarpEntity(scfa::BinaryReader& reader);
    void DecodeProcessInfoPair(scfa::BinaryReader& reader);
    void DecodeIssueCommand(scfa::BinaryReader& reader);
    void DecodeIssueFactoryCommand(scfa::BinaryReader& reader);
    void DecodeIncreaseCommandCount(scfa::BinaryReader& reader);
    void DecodeDecreaseCommandCount(scfa::BinaryReader& reader);
    void DecodeSetCommandTarget(scfa::BinaryReader& reader);
    void DecodeSetCommandType(scfa::BinaryReader& reader);
    void DecodeSetCommandCells(scfa::BinaryReader& reader);
    void DecodeRemoveCommandFromQueue(scfa::BinaryReader& reader);
    void DecodeExecuteLuaInSim(scfa::BinaryReader& reader);
    void DecodeLuaSimCallback(scfa::BinaryReader& reader);
    void DecodeDebugCommand(scfa::BinaryReader& reader);
    void DecodeEndGame();

    BVSet<EntId, EntIdUniverse> DecodeEntIdSet(scfa::BinaryReader& reader);
    void DecodeCommandData(scfa::BinaryReader& reader, const char* decodeContext, SSTICommandIssueData& outData);
    SSTITarget DecodeTarget(scfa::BinaryReader& reader, const char* decodeContext);
    void DecodeCells(scfa::BinaryReader& reader, scfa::core::FastVectorN<SOCellPos, 2>& cells);

    /**
     * Lowercases and slash-normalizes blueprint/resource identifiers.
     */
    static void NormalizeFilenameLowerSlash(fa::string& inOut);

    /**
     * Decodes one LuaObject payload from stream using decoder-owned Lua state.
     */
    void DecodeLuaObject(scfa::BinaryReader& reader, LuaPlus::LuaObject& out);

  public:
    ICommandSink* mSink = nullptr; // the sim
    // The replay recording: every received message is appended to it,
    // flushed at each `CMDST_Advance` and closed at `CMDST_EndGame`. Null when
    // the session does not record.
    fa::auto_ptr<scfa::Stream> mStream;
    RRuleGameRules* mRules = nullptr;
    LuaPlus::LuaState* mLuaState = nullptr;
  };
} // namespace moho
