// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CDecoder.h"

#include <utility>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

#include "scfa/core/algorithms/MD5.h"
#include "scfa/core/containers/String.h"
#include "scfa/core/utils/Logging.h"
#include "lua/LuaObject.h"
#include "moho/command/SSTICommandIssueData.h"
#include "moho/misc/DiagnosticBudget.h"
#include "moho/net/CMessage.h"
#include "moho/net/CMessageStream.h"
#include "moho/net/ECmdStreamOp.h"
#include "moho/render/camera/VTransform.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/resource/RResId.h"
#include "moho/sim/DesyncRecorder.h"
#include "moho/sim/SimStateVote.h"
#include "moho/sim/RRuleGameRules.h"
#include "moho/sim/SOCellPos.h"

namespace
{
  class XDecoderMessageError final : public std::runtime_error
  {
  public:
    explicit XDecoderMessageError(
      const char* message
    )
      : std::runtime_error(message ? message : "Decoder message error")
    {}

    /**
     * Constructs one decoder-message exception from one prebuilt message string.
     */
    explicit XDecoderMessageError(const fa::string& message);

    /**
     * Copy-constructs one decoder-message exception payload while preserving
     * the `std::runtime_error` base message state.
     */
    XDecoderMessageError(const XDecoderMessageError& other);

    /**
     * Destroys one decoder-message exception payload by delegating to
     * `std::runtime_error` teardown.
     */
    ~XDecoderMessageError() override = default;
  };

  /**
   * Copy-constructs one decoder-message exception payload while preserving
   * the `std::runtime_error` base message state.
   */
  XDecoderMessageError::XDecoderMessageError(
    const XDecoderMessageError& other
  )
    : std::runtime_error(other)
  {}

  /**
   * Constructs one decoder-message exception from one prebuilt message string.
   */
  XDecoderMessageError::XDecoderMessageError(
    const fa::string& message
  )
    : std::runtime_error(message.c_str())
  {}

  constexpr std::uint32_t kNoTargetEntityId = 0xF0000000u;

  [[noreturn]] void ThrowDecoderError(
    const fa::string& message
  )
  {
    throw XDecoderMessageError(message);
  }

  /**
   * Added in our engine implementation: payload bytes still unread in the message being decoded. The decoder reads
   * straight out of one in-memory `CMessageStream`, so this is everything a count field may still describe.
   */
  [[nodiscard]] std::size_t UnreadPayloadBytes(
    scfa::BinaryReader& reader
  )
  {
    return reader.stream()->BytesRead();
  }

  moho::DiagnosticBudget sDroppedCommandWarnings;
  constexpr int kMaxDroppedCommandWarnings = 100;
} // namespace

namespace moho
{
  /**
   * Initializes receiver links, steals optional stream ownership, and stores
   * sink/rules/lua decode dependencies.
   */
  CDecoder::CDecoder(
    ICommandSink* const sink,
    fa::auto_ptr<scfa::Stream>& stream,
    RRuleGameRules* const rules,
    LuaPlus::LuaState* const luaState
  )
    : IMessageReceiver()
    , mSink(sink)
    , mStream(stream)
    , mRules(rules)
    , mLuaState(luaState)
  {}

  /**
   * Destroys `mStream` (the recording stream, if any) as an ordinary member
   * and unlinks the receiver from its dispatcher. The body is empty.
   */
  CDecoder::~CDecoder() = default;

  namespace
  {
    CDecoder::MessageObserver sMessageObserver = nullptr;
    void* sMessageObserverContext = nullptr;
  } // namespace

  void CDecoder::SetMessageObserver(
    const MessageObserver observer,
    void* const context
  ) noexcept
  {
    sMessageObserverContext = context;
    sMessageObserver = observer;
  }

  /**
   * Appends incoming wire bytes into owned stream (if present) and dispatches
   * decode by opcode.
   */
  void CDecoder::ReceiveMessage(
    CMessage* message,
    CMessageDispatcher* dispatcher
  )
  {
    (void)dispatcher;

    // Added in our engine implementation (issue #723): while three or more simulating players vote on the game's
    // state, a state report is recorded after its decode, and only when the vote doesn't hold it back; held reports
    // that turn out to be a desync follow later (moho/sim/SimStateVote.h).
    const bool voting = SIM_StateVoteOn();
    const bool reportHeld = voting &&
      static_cast<ECmdStreamOp>(static_cast<std::uint8_t>(message->mBuff[0])) == ECmdStreamOp::CMDST_VerifyChecksum;

    // Record the raw message first (`Stream::Write`).
    if (mStream.get() != nullptr && !reportHeld) {
      mStream->Write(message->mBuff.start_, message->mBuff.Size());
    }
    if (sMessageObserver != nullptr) {
      sMessageObserver(*message, sMessageObserverContext);
    }

    DecodeMessage(*message);

    if (voting) {
      std::vector<char> late;
      const bool recordNow = SIM_StateVoteAfterDecode(*message, late);
      if (mStream.get() != nullptr) {
        if (!late.empty()) {
          mStream->Write(late.data(), late.size());
        }
        if (reportHeld && recordNow) {
          mStream->Write(message->mBuff.start_, message->mBuff.Size());
        }
      }
    }
  }

  /**
   * Builds a read-only message stream view and dispatches command-opcode decode. Game version 3835's exe jumped from
   * here into FAF's old desync fix (the same switch plus quit/pause bookkeeping).
   */
  void CDecoder::DecodeMessage(
    const CMessage& message
  )
  {
    CMessageStream stream(const_cast<CMessage*>(&message), CMessageStream::Access::kReadOnly);
    scfa::BinaryReader reader(&stream);

    const auto opcode = static_cast<ECmdStreamOp>(static_cast<std::uint8_t>(message.mBuff[0]));

    // Added in our engine implementation (issue #216): the desync recorder counts each
    // beat's player commands.
    if (
      opcode != ECmdStreamOp::CMDST_Advance && opcode != ECmdStreamOp::CMDST_SetCommandSource &&
      opcode != ECmdStreamOp::CMDST_VerifyChecksum
    ) {
      CDesyncRecorder::NoteCommandFor(mSink);
    }

    try {
      DecodeOpcode(opcode, reader);
    } catch (const XDecoderMessageError& error) {
      if (sDroppedCommandWarnings.Take(kMaxDroppedCommandWarnings)) {
        scfa::Warnf("CDecoder: dropping malformed command: %s", error.what());
      }
    } catch (const scfa::BinaryReader::PrematureEOF&) {
      if (sDroppedCommandWarnings.Take(kMaxDroppedCommandWarnings)) {
        scfa::Warnf("CDecoder: dropping truncated command (opcode 0x%02x)", static_cast<unsigned>(opcode));
      }
    }
  }

  /**
   * Added in our engine implementation: the opcode switch of `DecodeMessage`,
   * split out so the drop handling there wraps the whole decode.
   */
  void CDecoder::DecodeOpcode(
    const ECmdStreamOp opcode,
    scfa::BinaryReader& reader
  )
  {
    switch (opcode) {
    case ECmdStreamOp::CMDST_Advance:
      DecodeAdvance(reader);
      return;
    case ECmdStreamOp::CMDST_SetCommandSource:
      DecodeSetCommandSource(reader);
      return;
    case ECmdStreamOp::CMDST_CommandSourceTerminated:
      DecodeCommandSourceTerminated(reader);
      return;
    case ECmdStreamOp::CMDST_VerifyChecksum:
      DecodeVerifyChecksum(reader);
      return;
    case ECmdStreamOp::CMDST_RequestPause:
      DecodeRequestPause(reader);
      return;
    case ECmdStreamOp::CMDST_Resume:
      DecodeResume(reader);
      return;
    case ECmdStreamOp::CMDST_SingleStep:
      DecodeSingleStep(reader);
      return;
    case ECmdStreamOp::CMDST_CreateUnit:
      DecodeCreateUnit(reader);
      return;
    case ECmdStreamOp::CMDST_CreateProp:
      DecodeCreateProp(reader);
      return;
    case ECmdStreamOp::CMDST_DestroyEntity:
      DecodeDestroyEntity(reader);
      return;
    case ECmdStreamOp::CMDST_WarpEntity:
      DecodeWarpEntity(reader);
      return;
    case ECmdStreamOp::CMDST_ProcessInfoPair:
      DecodeProcessInfoPair(reader);
      return;
    case ECmdStreamOp::CMDST_IssueCommand:
      DecodeIssueCommand(reader);
      return;
    case ECmdStreamOp::CMDST_IssueFactoryCommand:
      DecodeIssueFactoryCommand(reader);
      return;
    case ECmdStreamOp::CMDST_IncreaseCommandCount:
      DecodeIncreaseCommandCount(reader);
      return;
    case ECmdStreamOp::CMDST_DecreaseCommandCount:
      DecodeDecreaseCommandCount(reader);
      return;
    case ECmdStreamOp::CMDST_SetCommandTarget:
      DecodeSetCommandTarget(reader);
      return;
    case ECmdStreamOp::CMDST_SetCommandType:
      DecodeSetCommandType(reader);
      return;
    case ECmdStreamOp::CMDST_SetCommandCells:
      DecodeSetCommandCells(reader);
      return;
    case ECmdStreamOp::CMDST_RemoveCommandFromQueue:
      DecodeRemoveCommandFromQueue(reader);
      return;
    case ECmdStreamOp::CMDST_DebugCommand:
      DecodeDebugCommand(reader);
      return;
    case ECmdStreamOp::CMDST_ExecuteLuaInSim:
      DecodeExecuteLuaInSim(reader);
      return;
    case ECmdStreamOp::CMDST_LuaSimCallback:
      DecodeLuaSimCallback(reader);
      return;
    case ECmdStreamOp::CMDST_EndGame:
      DecodeEndGame();
      return;
    default:
      break;
    }

    ThrowDecoderError(scfa::STR_Printf("Invalid opcode in the command queue: 0x%02x", std::to_underlying(opcode)));
  }

  void CDecoder::DecodeAdvance(
    scfa::BinaryReader& reader
  )
  {
    if (mStream) {
      mStream->VirtFlush();
    }

    std::int32_t beats = 0;
    reader.ReadExact(beats);
    mSink->AdvanceBeat(beats);
  }

  void CDecoder::DecodeSetCommandSource(
    scfa::BinaryReader& reader
  )
  {
    std::uint8_t source = 0;
    reader.ReadExact(source);
    mSink->SetCommandSource(static_cast<CommandSourceId>(source));
  }

  /**
   * Forwards `CMDST_CommandSourceTerminated` to the sink without consuming
   * any payload bytes.
   */
  void CDecoder::DecodeCommandSourceTerminated(
    scfa::BinaryReader& reader
  )
  {
    (void)reader;
    mSink->OnCommandSourceTerminated();
  }

  void CDecoder::DecodeVerifyChecksum(
    scfa::BinaryReader& reader
  )
  {
    scfa::MD5Digest digest{};
    reader.ReadWithoutFloats(digest);
    CSeqNo beat = 0;
    reader.ReadExact(beat);
    mSink->VerifyChecksum(digest, beat);
  }

  /**
   * Forwards `CMDST_RequestPause` to the sink without consuming any payload
   * bytes.
   */
  void CDecoder::DecodeRequestPause(
    scfa::BinaryReader& reader
  )
  {
    (void)reader;
    mSink->RequestPause();
  }

  /**
   * Forwards `CMDST_Resume` to the sink without consuming any payload bytes.
   */
  void CDecoder::DecodeResume(
    scfa::BinaryReader& reader
  )
  {
    (void)reader;
    mSink->Resume();
  }

  /**
   * Forwards `CMDST_SingleStep` to the sink without consuming any payload
   * bytes.
   */
  void CDecoder::DecodeSingleStep(
    scfa::BinaryReader& reader
  )
  {
    (void)reader;
    mSink->SingleStep();
  }

  void CDecoder::DecodeCreateUnit(
    scfa::BinaryReader& reader
  )
  {
    std::uint8_t armyIndex = 0;
    fa::string blueprintId;
    float heading = 0.0f;

    reader.ReadExact(armyIndex);
    reader.ReadString(&blueprintId);
    const auto pos = reader.ReadFloats<SCoordsVec2>();
    heading = reader.ReadExact<float>();

    RResId resId{};
    resId.name = blueprintId;
    NormalizeFilenameLowerSlash(resId.name);

    mSink->CreateUnit(static_cast<std::uint32_t>(armyIndex), resId, pos, heading);
  }

  void CDecoder::DecodeCreateProp(
    scfa::BinaryReader& reader
  )
  {
    fa::string blueprintPath;
    moho::math::Vector3f location{};
    reader.ReadString(&blueprintPath);
    location = reader.ReadFloats<moho::math::Vector3f>();
    mSink->CreateProp(blueprintPath.c_str(), location);
  }

  void CDecoder::DecodeDestroyEntity(
    scfa::BinaryReader& reader
  )
  {
    EntId entityId = 0;
    reader.ReadExact(entityId);
    mSink->DestroyEntity(entityId);
  }

  void CDecoder::DecodeWarpEntity(
    scfa::BinaryReader& reader
  )
  {
    EntId entityId = 0;
    VTransform transform{};
    reader.ReadExact(entityId);
    transform = reader.ReadFloats<VTransform>();
    mSink->WarpEntity(entityId, transform);
  }

  void CDecoder::DecodeProcessInfoPair(
    scfa::BinaryReader& reader
  )
  {
    EntId entityId = 0;
    fa::string key;
    fa::string value;

    reader.ReadExact(entityId);
    reader.ReadString(&key);
    reader.ReadString(&value);

    mSink->ProcessInfoPair(entityId, key.c_str(), value.c_str());
  }

  void CDecoder::DecodeIssueCommand(
    scfa::BinaryReader& reader
  )
  {
    const BVSet<EntId, EntIdUniverse> entities = DecodeEntIdSet(reader);
    SSTICommandIssueData commandData(EUnitCommandType::UNITCOMMAND_None);
    DecodeCommandData(reader, "CDecoder::DecodeIssueCommand()", commandData);

    std::uint8_t clearQueue = 0;
    reader.ReadExact(clearQueue);
    if (clearQueue >= 2u) {
      ThrowDecoderError(
        scfa::STR_Printf(
          "Illegal value for ClearQueue flag in CDecoder::DecodeIssueCommand(): %d", static_cast<int>(clearQueue)
        )
      );
    }

    mSink->IssueCommand(entities, commandData, clearQueue != 0);
  }

  void CDecoder::DecodeIssueFactoryCommand(
    scfa::BinaryReader& reader
  )
  {
    const BVSet<EntId, EntIdUniverse> entities = DecodeEntIdSet(reader);
    SSTICommandIssueData commandData(EUnitCommandType::UNITCOMMAND_None);
    DecodeCommandData(reader, "CDecoder::DecodeIssueFactoryCommand()", commandData);

    std::uint8_t clearQueue = 0;
    reader.ReadExact(clearQueue);
    if (clearQueue >= 2u) {
      ThrowDecoderError(
        scfa::STR_Printf(
          "Illegal value for ClearQueue flag in CDecoder::DecodeIssueCommand(): %d", static_cast<int>(clearQueue)
        )
      );
    }

    mSink->IssueFactoryCommand(entities, commandData, clearQueue != 0);
  }

  void CDecoder::DecodeIncreaseCommandCount(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    int count = 0;
    reader.ReadExact(commandId);
    reader.ReadExact(count);
    mSink->IncreaseCommandCount(commandId, count);
  }

  void CDecoder::DecodeDecreaseCommandCount(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    int count = 0;
    reader.ReadExact(commandId);
    reader.ReadExact(count);
    mSink->DecreaseCommandCount(commandId, count);
  }

  void CDecoder::DecodeSetCommandTarget(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    reader.ReadExact(commandId);

    const SSTITarget target = DecodeTarget(reader, "CDecoder::DecodeSetCommandTarget()");
    mSink->SetCommandTarget(commandId, target);
  }

  void CDecoder::DecodeSetCommandType(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    std::int32_t commandType = 0;
    reader.ReadExact(commandId);
    reader.ReadExact(commandType);
    mSink->SetCommandType(commandId, static_cast<EUnitCommandType>(commandType));
  }

  void CDecoder::DecodeSetCommandCells(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    scfa::core::FastVectorN<SOCellPos, 2> cells{};
    moho::math::Vector3f targetPosition{};

    reader.ReadExact(commandId);
    DecodeCells(reader, cells);
    targetPosition = reader.ReadFloats<moho::math::Vector3f>();

    mSink->SetCommandCells(commandId, cells, targetPosition);
  }

  void CDecoder::DecodeRemoveCommandFromQueue(
    scfa::BinaryReader& reader
  )
  {
    CmdId commandId = 0;
    EntId unitId = 0;
    reader.ReadExact(commandId);
    reader.ReadExact(unitId);
    mSink->RemoveCommandFromUnitQueue(commandId, unitId);
  }

  void CDecoder::DecodeExecuteLuaInSim(
    scfa::BinaryReader& reader
  )
  {
    fa::string functionName;
    LuaPlus::LuaObject args;
    reader.ReadString(&functionName);
    DecodeLuaObject(reader, args);
    mSink->ExecuteLuaInSim(functionName.c_str(), args);
  }

  void CDecoder::DecodeLuaSimCallback(
    scfa::BinaryReader& reader
  )
  {
    fa::string callbackName;
    LuaPlus::LuaObject args;
    reader.ReadString(&callbackName);
    DecodeLuaObject(reader, args);
    const BVSet<EntId, EntIdUniverse> entities = DecodeEntIdSet(reader);
    mSink->LuaSimCallback(callbackName.c_str(), args, entities);
  }

  void CDecoder::DecodeDebugCommand(
    scfa::BinaryReader& reader
  )
  {
    fa::string command;
    moho::math::Vector3f worldPos{};
    std::uint8_t focusArmy = 0;

    reader.ReadString(&command);
    worldPos = reader.ReadFloats<moho::math::Vector3f>();
    reader.ReadExact(focusArmy);

    const BVSet<EntId, EntIdUniverse> entities = DecodeEntIdSet(reader);
    mSink->ExecuteDebugCommand(command.c_str(), worldPos, static_cast<std::uint32_t>(focusArmy), entities);
  }

  void CDecoder::DecodeEndGame()
  {
    mStream.reset();
    mSink->EndGame();
  }

  BVSet<EntId, EntIdUniverse> CDecoder::DecodeEntIdSet(
    scfa::BinaryReader& reader
  )
  {
    BVSet<EntId, EntIdUniverse> entities{};
    std::uint32_t count = 0;
    reader.ReadExact(count);

    if (count == 0) {
      return entities;
    }

    // Added in our engine implementation: the count must fit in the message.
    if (count > UnreadPayloadBytes(reader) / sizeof(EntId)) {
      ThrowDecoderError(scfa::STR_Printf("EntIdSet count %u exceeds the message in DecodeEntIdSet", count));
    }

    scfa::core::FastVectorN<EntId, 4> rawIds(static_cast<std::size_t>(count));
    reader.Read(rawIds.start_, static_cast<std::size_t>(count) * sizeof(EntId));

    const auto firstEntityId = static_cast<std::uint32_t>(rawIds[0]);
    const auto firstType = firstEntityId >> 28;
    entities.Add(rawIds[0]);

    if (count > 1u) {
      // The ids arrive sorted, so adding the last one second sizes the bit set
      // once. It is also the one `Add` the compiler left out of line.
      //
      // Added in our engine implementation: we do. The bit set spans
      // first..last id, so an unchecked last id of another type made a two-id
      // set allocate up to 512 MB; within one type the span is at most 32 MB. A
      // set the engine writes never mixes types (only units are ever selected),
      // so only a forged command is refused here.
      const auto lastEntityId = static_cast<std::uint32_t>(rawIds[static_cast<std::size_t>(count - 1u)]);
      if ((lastEntityId >> 28) != firstType) {
        ThrowDecoderError(
          scfa::STR_Printf(
            "Attempt to construct EntIdSet from different kinds of IDs (%d and %d) in DecodeEntIdSet",
            static_cast<int>(firstType),
            static_cast<int>(lastEntityId >> 28)
          )
        );
      }
      entities.Add(rawIds[static_cast<std::size_t>(count - 1u)]);

      for (std::uint32_t i = 1u; i < (count - 1u); ++i) {
        const auto entityId = static_cast<std::uint32_t>(rawIds[static_cast<std::size_t>(i)]);
        const auto entityType = entityId >> 28;
        if (entityType != firstType) {
          ThrowDecoderError(
            scfa::STR_Printf(
              "Attempt to construct EntIdSet from different kinds of IDs (%d and %d) in DecodeEntIdSet",
              static_cast<int>(firstType),
              static_cast<int>(entityType)
            )
          );
        }

        entities.Add(rawIds[static_cast<std::size_t>(i)]);
      }
    }

    return entities;
  }

  void CDecoder::DecodeCommandData(
    scfa::BinaryReader& reader,
    const char* decodeContext,
    SSTICommandIssueData& commandData
  )
  {
    commandData.mCommandType = EUnitCommandType::UNITCOMMAND_None;
    commandData.mLuaState = mLuaState ? mLuaState->GetCState() : nullptr;

    reader.ReadExact(commandData.nextCommandId);
    reader.ReadExact(commandData.unk04);

    std::uint8_t commandType = 0;
    reader.ReadExact(commandType);
    if (commandType >= 0x28u) {
      ThrowDecoderError(
        scfa::STR_Printf("Illegal command type in %s/DecodeCommandData()", decodeContext ? decodeContext : "")
      );
    }
    commandData.mCommandType = static_cast<EUnitCommandType>(commandType);

    reader.ReadExact(commandData.mIndex);

    const fa::string targetContext = fa::string(decodeContext ? decodeContext : "") + "/DecodeCommandData()";
    commandData.mTarget = DecodeTarget(reader, targetContext.c_str());
    commandData.mTarget2 = DecodeTarget(reader, targetContext.c_str());

    reader.ReadExact(commandData.unk38);
    if (commandData.unk38 != -1) {
      commandData.mOri = reader.ReadFloats<moho::math::Quaternionf>();
      commandData.unk4C = reader.ReadExact<float>();
    }

    fa::string blueprintId;
    reader.ReadString(&blueprintId);
    if (!blueprintId.empty()) {
      RResId lookupId{};
      lookupId.name = blueprintId;
      NormalizeFilenameLowerSlash(lookupId.name);

      commandData.mBlueprint = mRules ? static_cast<RUnitBlueprint*>(mRules->GetEntityBlueprint(lookupId)) : nullptr;
      if (!commandData.mBlueprint) {
        ThrowDecoderError(scfa::STR_Printf("Illegal blueprint ID in %s", targetContext.c_str()));
      }
    } else {
      commandData.mBlueprint = nullptr;
    }

    DecodeCells(reader, commandData.mCells);
    reader.ReadExact(commandData.unk70);
    reader.ReadExact(commandData.unk74);
    DecodeLuaObject(reader, commandData.mObject);
  }

  SSTITarget CDecoder::DecodeTarget(
    scfa::BinaryReader& reader,
    const char* decodeContext
  )
  {
    std::uint8_t targetType = 0;
    reader.ReadExact(targetType);

    SSTITarget target{};
    target.mEntityId = kNoTargetEntityId;
    target.mPos = moho::math::Vector3f(0.0f, 0.0f, 0.0f);

    switch (targetType) {
    case 0:
      target.mType = EAiTargetType::AITARGET_None;
      return target;
    case 1:
      target.mType = EAiTargetType::AITARGET_Entity;
      reader.ReadExact(target.mEntityId);
      return target;
    case 2:
      target.mType = EAiTargetType::AITARGET_Ground;
      target.mPos = reader.ReadFloats<moho::math::Vector3f>();
      return target;
    default:
      break;
    }

    ThrowDecoderError(scfa::STR_Printf("Illegal target type in %s/DecodeTarget()", decodeContext ? decodeContext : ""));
  }

  /**
   * Fixed by calling the container's own `resize()`, which already implements the same inline-vs-heap distinction
   * faithfully (`FastVector.h`'s `Resize`/`GrowToCapacity`/`ResetInline_` family).
   */
  void CDecoder::DecodeCells(
    scfa::BinaryReader& reader,
    scfa::core::FastVectorN<SOCellPos, 2>& cells
  )
  {
    std::int32_t count = 0;
    reader.ReadExact(count);

    // Added in our engine implementation: a negative count or one larger than
    // the message would have resized the vector to billions of cells first.
    if (count < 0 || static_cast<std::size_t>(count) > UnreadPayloadBytes(reader) / sizeof(SOCellPos)) {
      ThrowDecoderError(scfa::STR_Printf("Invalid cell count %d in DecodeCells", count));
    }

    cells.resize(static_cast<std::size_t>(count));
    if (count != 0) {
      reader.ReadWithoutFloats(cells.start_, static_cast<std::size_t>(count));
    }
  }

  /**
   * Lowercases and slash-normalizes blueprint/resource identifiers.
   */
  void CDecoder::NormalizeFilenameLowerSlash(
    fa::string& inOut
  )
  {
    scfa::STR_NormalizeFilenameLowerSlash(inOut);
  }

  /**
   * Decodes one LuaObject payload from stream using decoder-owned Lua state.
   */
  void CDecoder::DecodeLuaObject(
    scfa::BinaryReader& reader,
    LuaPlus::LuaObject& out
  )
  {
    // Added in our engine implementation: an error raised while the payload is
    // rebuilt (a short payload, or Lua refusing a key such as NaN) is a
    // malformed command like any other decode error, so the command is dropped
    // instead of the beat failing. Running out of memory is not a property of
    // the command and still propagates.
    try {
      out.SCR_FromByteStream(out, mLuaState, &reader);
    } catch (const std::bad_alloc&) {
      throw;
    } catch (const std::exception& error) {
      ThrowDecoderError(scfa::STR_Printf("Malformed Lua payload: %s", error.what()));
    }
  }
} // namespace moho
