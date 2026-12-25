// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Part of Sim.cpp, included there: Sim accessors, checksums and resume.

/**
 * Returns the shared particle buffer, allocating and binding it lazily on
 * first use.
 */
SParticleBuffer* Sim::GetParticleBuffer()
{
  // Added in our engine implementation (sim_ParallelEffects): an effect tick on a sim worker
  // appends to its chunk's buffer, which CEffectManagerImpl::TickParallel then commits here in
  // list order.
  if (SParticleBuffer* const chunkBuffer = EffectTickChunkParticleBuffer(); chunkBuffer != nullptr) {
    return chunkBuffer;
  }

  if (!mParticleBuffer) {
    mParticleBuffer.reset(new SParticleBuffer());
  }

  return mParticleBuffer.get();
}

/**
 * Computes the center of the current map in terrain grid coordinates from
 * the backing heightfield dimensions and returns a zero-elevation vector.
 */
moho::math::Vector3f Sim::CenterOfMap() const
{
  const CHeightField* const field = mMapData->GetHeightField();

  moho::math::Vector3f center{};
  center.x = static_cast<float>(field->width - 1) * 0.5f;
  center.y = 0.0f;
  center.z = static_cast<float>(field->height - 1) * 0.5f;
  return center;
}

LuaPlus::LuaState* Sim::GetLuaState() const noexcept
{
  return mLuaState;
}

/**
 * Logs the attempt, tracks its command source, hashes the enabled flag,
 * and returns whether the current simulation permits cheats.
 */
bool Sim::CheatsEnabled()
{
  if (mCheatsEnabled) {
    if (IsSimReportCheatsEnabled()) {
      scfa::Warnf("%s has cheated!", GetCurrentCommandSourceName());
    }
  } else {
    scfa::Warnf("%s attempted to cheat!", GetCurrentCommandSourceName());
  }

  if (IsSimDebugCheatsEnabled()) {
    std::uintptr_t frames[16]{};
    fa::string callstackText{};
    const int frameCount = GetCallStackFrames(frames);
    FormatCallStack(&callstackText, frameCount, frames);
    Logf("%s", callstackText.c_str());
  }

  if (mCurCommandSource != kInvalidCommandSource) {
    const int cheaterSource = static_cast<int>(mCurCommandSource);
    const auto it = std::find(mCheaters.begin(), mCheaters.end(), cheaterSource);
    if (it == mCheaters.end()) {
      mCheaters.push_back(cheaterSource);
    }
  }

  mContext.Update(&mCheatsEnabled, 1u);
  return mCheatsEnabled;
}

/**
 * Validates whether current command source may issue actions on one army, with
 * cheat fallback when source authorization fails.
 */
bool Sim::OkayToMessWith(
  SimArmy* army
)
{
  auto* armyImpl = static_cast<CArmyImpl*>(army);
  if (!armyImpl) {
    return CheatsEnabled();
  }

  if (armyImpl->mVarDat.mIsOutOfGame) {
    return false;
  }

  const uint32_t sourceId = static_cast<uint32_t>(mCurCommandSource);
  if (sourceId != kInvalidCommandSource && armyImpl->mVarDat.mValidCommandSources.Contains(sourceId)) {
    return true;
  }

  return CheatsEnabled();
}

/**
 * Resolves entity owner army and delegates permission checks to army-level policy.
 */
bool Sim::OkayToMessWith(
  Entity* entity
)
{
  return OkayToMessWith(entity ? static_cast<SimArmy*>(entity->ArmyRef) : nullptr);
}

/**
 * Checks each command unit-set entry against command-source permissions and
 * requires cheats for unusable or unauthorized entries.
 */
bool Sim::OkayToMessWith(
  CUnitCommand* cmd
)
{
  if (!cmd) {
    return false;
  }

  Entity** unitSetIt = cmd->mUnitSet.mVec.begin();
  Entity** unitSetEnd = cmd->mUnitSet.mVec.end();
  if (unitSetIt == unitSetEnd) {
    return true;
  }

  while (unitSetIt != unitSetEnd) {
    Unit* const unit = static_cast<Unit*>(*unitSetIt);
    if (unit == nullptr) {
      if (!CheatsEnabled()) {
        return false;
      }
      ++unitSetIt;
      continue;
    }

    Entity* entity = unit;
    if (!OkayToMessWith(entity)) {
      return false;
    }

    ++unitSetIt;
  }

  return true;
}

/**
 * Initializes one desync entry from beat/army metadata and both checksum
 * digest payloads.
 */
SDesyncInfo::SDesyncInfo(
  const std::int32_t beatValue,
  const std::int32_t armyValue,
  const scfa::MD5Digest& expectedHash,
  const scfa::MD5Digest& remoteHash
)
  : beat(beatValue)
  , army(armyValue)
  , hash1(expectedHash)
  , hash2(remoteHash)
{}

/**
 * Validates one remote beat checksum against the local rolling hash ring,
 * records a desync entry on mismatch, and clears the cached desync log list.
 */
void Sim::VerifyChecksum(
  const scfa::MD5Digest& checksum,
  const CSeqNo beat
)
{
  if (mCurCommandSource == kInvalidCommandSource) {
    return;
  }

  const int oldestBeat = static_cast<int>(mCurBeat) - 128;
  if (beat < oldestBeat) {
    Logf(
      "Ignoring verify of beat %d because that was %d beats ago and we only have data for %d beats.",
      beat,
      static_cast<int>(mCurBeat) - beat,
      128
    );
    return;
  }

  if (beat >= static_cast<int>(mCurBeat)) {
    Logf("Ignoring verify of beat %d because it is in the future.", beat);
    return;
  }

  scfa::MD5Digest* expected = &mSimHashes[beat & 0x7F];

  const bool same = std::memcmp(expected, &checksum, sizeof(scfa::MD5Digest)) == 0;
  const bool voting = SIM_StateVoteOn();

  // Added in our engine implementation (issue #216): every compared report, matching or not,
  // so a dump shows who agrees with whom. While the simulating players vote (issue #723) a differing report waits for
  // the vote: the recorder hears of it only if the vote makes it a desync.
  if (!voting || same) {
    if (CDesyncRecorder* const recorder = CDesyncRecorder::For(this)) {
      recorder->NoteChecksum(*this, beat, mCurCommandSource, checksum, *expected);
    }
  }

  // Added in our engine implementation (issue #723): with three or more simulating players the report goes to their
  // vote, which raises a desync only when most of them don't hold this player's state.
  if (voting) {
    SIM_StateVoteReport(*this, beat, mCurCommandSource, checksum, *expected);
    return;
  }

  if (same) {
    return;
  }

  RaiseDesync(beat, mCurCommandSource, *expected, checksum);
}

void Sim::RaiseDesync(
  const int beat,
  const int source,
  const scfa::MD5Digest& ours,
  const scfa::MD5Digest& reported
)
{
  const SDesyncInfo desync(beat, source, ours, reported);
  mDesyncs.push_back(desync);

  const fa::string incomingHash = reported.ToString();
  const fa::string simHash = ours.ToString();
  const char* const sourceName = source >= 0 && static_cast<std::size_t>(source) < mCommandSources.size()
    ? mCommandSources[static_cast<std::size_t>(source)].mName.c_str()
    : "???";

  scfa::Warnf(kChecksumMismatchFormat, beat, simHash.c_str(), incomingHash.c_str(), sourceName);

  mIsDesyncFree = false;
  mDesyncLogLines.clear();
}

void Sim::RequestPause()
{
  if (mPausedByCommandSource != -1) {
    return;
  }

  if (
    mCurCommandSource == kInvalidCommandSource || static_cast<std::size_t>(mCurCommandSource) >= mCommandSources.size()
  ) {
    return;
  }

  // Three-way, not two: only a timeout budget of exactly zero refuses the
  // pause. A negative budget means unlimited, and pauses without spending
  // anything -- which is what every local player has, since SessionStartup
  // seeds `mTimeouts = -1`.
  int& timeouts = mCommandSources[mCurCommandSource].mTimeouts;
  if (timeouts == 0) {
    return;
  }

  if (timeouts > 0) {
    --timeouts;
  }
  mPausedByCommandSource = mCurCommandSource;
}

void Sim::Resume()
{
  if (mCurCommandSource != kInvalidCommandSource) {
    mPausedByCommandSource = -1;
  }
}

void Sim::SingleStep()
{
  if (mPausedByCommandSource != -1 && mCurCommandSource != kInvalidCommandSource) {
    mSingleStep = true;
  }
}
