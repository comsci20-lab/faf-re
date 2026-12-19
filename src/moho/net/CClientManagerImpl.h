// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once
#include <memory>
#include "moho/net/NetworkWaitTracker.h"

#include "legacy/thread/Mutex.h"
#include "scfa/core/streams/PipeStream.h"
#include "scfa/core/time/Timer.h"
#include "IClientManager.h"
#include "legacy/containers/Vector.h"
#include "lua/LuaObject.h"
#include "moho/command/ICommandSink.h"
#include "moho/net/CommandStreamCheck.h"
#include "moho/net/PeerFeatures.h"
#include "moho/net/CRejoinFeed.h"

namespace moho
{
  class INetConnector;
  class INetConnection;
  class CClientBase;
  class CLocalClient;
  class CNullClient;
  class CMessageStream;
  class CClientManagerImpl;

  /**
   * The sending half of the command stream: every `ICommandSink` call becomes
   * one `CMDST_*` message handed to the client manager
   * (`ProcessClients`). `CDecoder` is the receiving half. Owned by
   * `CSimDriver::mMarshaller`, which is the only place one is built.
   */
  class CMarshaller final : public ICommandSink
  {
  public:
    /**
     * Initializes marshaller vtable and binds owner client-manager pointer.
     */
    explicit CMarshaller(CClientManagerImpl* manager);

    /**
     * Marshals `CMDST_SetCommandSource` with 1-byte source id.
     */
    void SetCommandSource(CommandSourceId sourceId) override;

    /**
     * Marshals `CMDST_CommandSourceTerminated` without payload.
     */
    void OnCommandSourceTerminated() override;

    /**
     * Marshals `CMDST_VerifyChecksum` payload (`MD5Digest`, `CSeqNo`).
     */
    void VerifyChecksum(const scfa::MD5Digest& digest, CSeqNo seqNo) override;

    /**
     * Marshals `CMDST_RequestPause` without payload.
     */
    void RequestPause() override;

    /**
     * Marshals `CMDST_Resume` without payload.
     */
    void Resume() override;

    /**
     * Marshals `CMDST_SingleStep` without payload.
     */
    void SingleStep() override;

    /**
     * Marshals `CMDST_CreateUnit` (army byte, blueprint id, position, heading).
     */
    void CreateUnit(uint32_t armyIndex, const RResId& blueprintId, const SCoordsVec2& pos, float heading) override;

    /**
     * Marshals `CMDST_CreateProp` (blueprint id string and world position).
     */
    void CreateProp(const char* blueprintPath, const moho::math::Vector3f& pos) override;

    /**
     * Marshals `CMDST_DestroyEntity` with entity id payload.
     */
    void DestroyEntity(EntId entityId) override;

    /**
     * Marshals `CMDST_WarpEntity` (entity id + transform).
     */
    void WarpEntity(EntId entityId, const VTransform& transform) override;

    /**
     * Marshals `CMDST_ProcessInfoPair` (`EntId` + key/value strings).
     */
    void ProcessInfoPair(EntId entityId, scfa::StrArg key, scfa::StrArg value) override;

    /**
     * Marshals `CMDST_IssueCommand` (entity set + command data + clear flag).
     */
    void IssueCommand(
      const BVSet<EntId, EntIdUniverse>& entities,
      const SSTICommandIssueData& commandData,
      bool clear
    ) override;

    /**
     * Marshals `CMDST_IssueFactoryCommand` (entity set + command data + clear flag).
     */
    void IssueFactoryCommand(
      const BVSet<EntId, EntIdUniverse>& entities,
      const SSTICommandIssueData& commandData,
      bool clear
    ) override;

    /**
     * Marshals `CMDST_IncreaseCommandCount` (`CmdId`, count delta).
     */
    void IncreaseCommandCount(CmdId cmdId, int count) override;

    /**
     * Marshals `CMDST_DecreaseCommandCount` (`CmdId`, count delta).
     */
    void DecreaseCommandCount(CmdId cmdId, int count) override;

    /**
     * Marshals `CMDST_SetCommandTarget` (`CmdId`, target payload).
     */
    void SetCommandTarget(CmdId cmdId, const SSTITarget& target) override;

    /**
     * Marshals `CMDST_SetCommandType` (`CmdId`, command type enum value).
     */
    void SetCommandType(CmdId cmdId, EUnitCommandType type) override;

    /**
     * Marshals `CMDST_SetCommandCells` (`CmdId`, cell list, target position).
     */
    void SetCommandCells(
      CmdId cmdId,
      const scfa::core::FastVector<SOCellPos>& cells,
      const moho::math::Vector3<float>& pos
    ) override;

    /**
     * Marshals `CMDST_RemoveCommandFromQueue` (`CmdId`, unit/entity id).
     */
    void RemoveCommandFromUnitQueue(CmdId cmdId, EntId entityId) override;

    /**
     * Marshals `CMDST_ExecuteLuaInSim` (function string + Lua byte stream).
     */
    void ExecuteLuaInSim(const char* functionName, const LuaPlus::LuaObject& args) override;

    /**
     * Marshals `CMDST_LuaSimCallback` (callback, Lua args, entity set).
     */
    void LuaSimCallback(
      const char* callbackName,
      const LuaPlus::LuaObject& args,
      const BVSet<EntId, EntIdUniverse>& entities
    ) override;

    /**
     * Marshals `CMDST_DebugCommand` (string, world pos, army byte, selected entities).
     */
    void ExecuteDebugCommand(
      const char* commandText,
      const moho::math::Vector3<float>& worldPos,
      uint32_t armyIndex,
      const BVSet<EntId, EntIdUniverse>& entities
    ) override;

    /**
     * Marshals `CMDST_Advance` with beat delta payload.
     */
    void AdvanceBeat(int beatDelta) override;

    /**
     * Marshals `CMDST_EndGame` without payload.
     */
    void EndGame() override;

  private:
    /**
     * Writes count + sorted entity ids from `BVSet<EntId,EntIdUniverse>`.
     */
    void WriteEntIdSet(CMessageStream& stream, const BVSet<EntId, EntIdUniverse>& entities);

    /**
     * Writes `SSTICommandIssueData` wire payload in engine order.
     */
    void WriteCommandData(CMessageStream& stream, const SSTICommandIssueData& commandData);

    /**
     * Writes compact target payload: target type byte + type-specific data.
     */
    void WriteTarget(CMessageStream& stream, const SSTITarget& target);

    /**
     * Writes compact SOCellPos vector payload (count + raw cell array).
     */
    static void WriteCells(CMessageStream& stream, const scfa::core::FastVector<SOCellPos>& cells);

  public:
    CClientManagerImpl* mClientManager{nullptr};
  };

  class CClientManagerImpl : public IClientManager
  {
  public:
    /**
     * Initializes client-manager runtime state, client vector storage, and
     * timing/connectivity lanes.
     */
    CClientManagerImpl(std::size_t clientCount, INetConnector* connector, int gameSpeed, bool adjustableGameSpeed);

    /**
     * Destroys owned clients, tears down connector ownership lanes, and then
     * falls through normal member/base destruction order.
     */
    virtual ~CClientManagerImpl();

    virtual IClient* CreateLocalClient(const char* name, int32_t index, int32_t ownerId, unsigned int sourceId);

    virtual IClient*
    CreateNetClient(const char* name, int32_t index, int32_t ownerId, uint32_t sourceId, INetConnection* connection);

    virtual IClient* CreateReplayClient(scfa::Stream**, BVIntSet* set);

    virtual IClient* CreateNullClient(const char* name, int32_t index, int32_t ownerId, uint32_t sourceId);

    virtual INetConnector* GetConnector();

    virtual size_t NumberOfClients();

    virtual IClient* GetClient(int idx);

    virtual IClient* GetClientWithData(int32_t ownerId);

    virtual IClient* GetLocalClient();

    virtual void SetUIInterface(IClientMgrUIInterface*);

    virtual void Cleanup();

    virtual bool IsEveryoneReady();

    virtual void SetSimRate(int rate);

    virtual int GetSimRate();

    virtual int GetSimRateRequested();

    virtual void BroadcastIntParam(int value);

    virtual void ProcessClients(CMessage& msg);

    /**
     * Added in our engine implementation (net_FlushBeats): sends what the connections hold now, without waiting for
     * net_SendDelay.
     */
    void FlushConnections();

    virtual void DoBeat();

    virtual void SelectEvent(HANDLE ev);

    virtual void GetPartiallyQueuedBeat(int& out);

    virtual void GetAvailableBeat(int& out);

    virtual void UpdateStates(int beat);

    virtual SSendStampWindow GetBetween(int since);

    virtual SClientBottleneckInfo GetBottleneckInfo();
    // Nonvirtual diagnostics: no changes to the engine object layout or protocol.
    void RecordNetworkWaitDemand(bool active, bool waiting, int targetBeat);
    void RefreshNetworkWaitDiagnostics();
    std::vector<NetworkWaitMetrics> GetNetworkWaitMetrics();

    virtual void Debug();

    virtual void Disconnect();

  private:
    /**
     * Returns whether all non-ejected clients have queued data through `beat`.
     * Clients marked `mEjectPending` are treated as non-blocking.
     */
    [[nodiscard]] bool ClientNeedsFullyQueuedBeatsUntil(int beat);

    /**
     * Returns whether every client reports readiness for `beat` via
     * `CClientBase::IsReadyForBeat`.
     */
    [[nodiscard]] bool EveryoneResponsiveSince(int beat);

  public:
    fa::recursive_mutex mLock;
    IClientMgrUIInterface* mInterface{nullptr};
    fa::vector<CClientBase*> mClients;
    INetConnector* mConnector{nullptr};
    CClientBase* mLocalClient{nullptr};
    bool mWeAreReady{false};
    bool mEveryoneIsReady{false};
    int mDispatchedBeat{0};
    int mAvailableBeat{0};
    int mFullyQueuedBeat{0};
    int mPartiallyQueuedBeat{0};
    int mGameSpeedClock{0};
    int mGameSpeedRequester{0};
    int mGameSpeed{0};
    bool mAdjustableGameSpeed{false};
    HANDLE mCurrentEvent{nullptr};
    int gap{0};
    scfa::time::Timer mTimer3;
    SSendStampBuffer mStampBuffer;
    scfa::PipeStream mStream;
    // The command source `CClientBase::UpdateState` last announced in
    // `mStream`. It is shared by every client and kept across beats, so a
    // `CMDST_SetCommandSource` is written only when the sender changes. 0xFF
    // means none yet.
    CommandSourceId mLastEmittedCommandSource{0xFF};
    // True while `DoBeat` runs. Clients that receive data while it is set skip
    // `SetEvent`, because `DoBeat` is already draining. Read by
    // `CLocalClient::Process`, `CReplayClient::Process` and the replay thread.
    bool mInDoBeat{false};
    scfa::time::Timer mDispatchedTimer;
    scfa::time::Timer mTimer2;

    // Added in our engine implementation: compares every player's command
    // stream as each client received it (CommandStreamCheck.h). Null when
    // net_CheckOrderStreams was off as the game began.
    std::unique_ptr<CommandStreamCheck> mStreamCheck;

    // Added in our engine implementation (issue #285): what this client and the
    // others support. Ask this, and add features to it (docs/PEER_FEATURES.md).
    std::unique_ptr<CPeerFeatures> mPeerFeatures;

    // Added in our engine implementation (issue #275): set when this session
    // catches up from a recorded command stream, before the driver exists. Null
    // in every other session.
    std::unique_ptr<CRejoinFeed> mRejoinFeed;

    /**
     * Added in our engine implementation (issue #275): true while `mRejoinFeed` keeps the driver from issuing beats;
     * see `CRejoinFeed::HoldIssue`. Takes `mLock`.
     */
    [[nodiscard]] bool RejoinHoldsIssue(int& nextIssueBeat);

    /// Added in our engine implementation (issue #275): this session still plays the
    /// recording. Takes `mLock`.
    [[nodiscard]] bool RejoinCatchingUp();

    /// Added in our engine implementation (issue #275): beats a sim loaded from a save starts
    /// past. Takes `mLock`.
    [[nodiscard]] int RejoinSkippedBeats();

    /**
     * Added in our engine implementation: called when `mStreamCheck` has new findings (a stream that reached players
     * differently). Logs each and tells the user. With net_CheckOrderStreams 2 no later beat is made available.
     */
    void NoteDivergentOrders();

    /**
     * Added in our engine implementation (wld_PreciseSharedStart): a client's ready message was handled here (the local
     * client's own as it sends it); the time is kept for `EstimateSharedStartUs`.
     */
    void NoteClientReady(int clientIndex);

    /**
     * Added in our engine implementation (wld_PreciseSharedStart): the moment the last player's ready message left its
     * sender, on the steady clock in microseconds.
     */
    [[nodiscard]] std::int64_t EstimateSharedStartUs(bool logDetails = false);

    /**
     * Added in our engine implementation: whether `source` belongs to a client whose own acknowledgement disagreed with
     * the stream this client received from it (`CommandStreamCheck::ProvenAltered`).
     */
    [[nodiscard]] bool OrdersAlteredFrom(CommandSourceId source);
  };

  /**
   * Allocates and constructs one `CClientManagerImpl`.
   */
  CClientManagerImpl* CLIENT_CreateClientManager(
    std::size_t clientCount,
    INetConnector* connector,
    int gameSpeed,
    bool adjustableGameSpeed
  );

} // namespace moho
