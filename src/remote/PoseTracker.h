// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

#include "remote/AnimationTracks.h"
#include "remote/wire/PoseLane.h"

// Engine addition, server mode (plan WP8.1, research/WP8-pose-lane.md): the units' animation poses for a server's
// views. Once a beat, on the sim thread, every unit's current pose is compared bone by bone with what was last sent
// of it; a bone that moved past the tolerance (research/M0.3-changed-bones.md: 0.001 in position, 0.0001 in a
// quaternion component) or changed its flags is sent and becomes the new value. Every client that held the unit since
// holds those values, so each view's lane is that beat's changed bones of the units its client held last beat, and
// every bone of a unit new to it. The pipeline's threads read the beat's results until the next beat's `Refresh`.

namespace moho
{
  class CAniActor;
  class CAniPose;
  class Entity;
  class Unit;
} // namespace moho

namespace scfa::remote::wire
{
  class CSessionTableWriters;
} // namespace scfa::remote::wire

namespace scfa::remote
{
  class CPoseTracker
  {
  public:
    CPoseTracker() = default;
    CPoseTracker(const CPoseTracker&) = delete;
    CPoseTracker& operator=(const CPoseTracker&) = delete;
    ~CPoseTracker();

    /**
     * #118: from now on the animation step tells this tracker which bones it changed (`moho::gAniPoseUpdatedHook`),
     * while they're in cache on the pose jobs' threads; `Refresh` then reads only those. One tracker per process.
     */
    void InstallHook();
    /** A bone's local transform and flags as last read, to skip the ones that didn't change at all. */
    struct SRawBone
    {
      float transform[7]; // the `VTransform` as stored
      std::uint32_t flags;
    };

    struct SUnit;

    /**
     * Plan WP8.5: an animation a unit's animation manipulator plays, as every client holding the unit plays it
     * (`sent`, its `beatsAgo` unused: `originBeat` instead), and what the server keeps to play it the same way.
     */
    struct STrack
    {
      wire::SPoseTrack sent;
      std::uint32_t originBeat = 0; // the tracker's beat `sent.time` is the time of
      SAnimBinding binding;
      float lastActual = 0.0f; // the manipulator's time last beat, for the step
      float lastStep = 0.0f;   // the step it took last beat, for the ramp
    };

    /**
     * What the animation hook reads and writes of one unit, during the sim's tick (the pipeline's threads never read
     * it): the bones as last read, a bit per bone whose raw value changed since, and whether the hook saw an update.
     */
    struct SHookState
    {
      std::vector<SRawBone> raw;
      std::vector<std::uint64_t> dirty;              // a bit per bone that moved past the tolerance: `pending` holds it
      std::vector<wire::SPoseBone> mirror;           // `SUnit::sent` as of the last beat (the hook's own copy)
      std::vector<wire::SPoseBone> pending;          // a marked bone's quantised value, for `Refresh`
      const void* skeleton = nullptr;                // the hook only marks a pose of this skeleton and `raw`'s size
      const moho::CAniActor* indexedUnder = nullptr; // its key in the hook's index, if any
      SUnit* owner = nullptr;                        // the unit (units keep their addresses)
      bool queued = false;                           // in this beat's list of marked units
    };

    struct SUnit
    {
      std::uint32_t id = 0;
      moho::Entity* entity = nullptr;
      moho::Unit* unit = nullptr;               // null: not a unit
      const void* skeleton = nullptr;           // the skeleton of the pose read last
      const moho::CAniActor* actor = nullptr;   // the actor read last
      std::uint8_t quietReads = 0;              // reads in a row with no enabled manipulator (past 2: not read)
      std::vector<wire::SPoseBone> sent;        // every bone as the clients that held the unit since hold it
      std::unique_ptr<SHookState> hook;         // its own address: the hook's index points at it while units move
      std::vector<std::uint16_t> changed;       // this beat's, ascending
      std::vector<wire::SPoseBone> differences; // each changed bone's step from what the clients held
      bool reset = false;                       // this beat: every client gets it whole (a new unit, or a new skeleton)
      std::uint32_t visited = 0;                // the beat (+1) `ReadAll` last listed it in
      bool dropped = false;                     // left the sim this beat; freed after the beat's read
      // Plan WP8.5, with `EnableTracks`: the animations its clients play, and a byte per bone they take from them
      // (its `sent` value is then what they held when it was covered). This beat: whether `tracks` changed, and
      // the bones whose covered byte flipped (ascending).
      std::vector<STrack> tracks;
      std::vector<std::uint8_t> covered;
      bool tracksChanged = false;
      bool tracksTimingOnly = false; // with `tracksChanged`: the same tracks, new timing
      bool stillBefore = true;       // last beat its clients' playback moved no bone (no tracks, or all at step 0)
      std::vector<std::uint16_t> flips;
    };

    /**
     * This beat's units (as `CSharedUnitStats::Refresh` takes them: family-0 ids ascending and their entities), on
     * the sim thread; reads their poses on the sim's workers with `parallel`.
     */
    void Refresh(std::span<const std::uint32_t> ids, std::span<moho::Entity* const> entities, bool parallel);

    /**
     * Plan WP8.5 (stage B), before the first beat: the clients play the units' animations themselves. Each beat a
     * unit's animation manipulators (enabled, every bone on) become its tracks, named in `names` (whose pending
     * entries go out before the beat's lanes); a bone the tracks' playback gives within the tolerance isn't sent.
     */
    void EnableTracks(
      wire::CSessionTableWriters& names
    ) noexcept
    {
      mNames = &names;
    }
    [[nodiscard]] bool TracksOn() const noexcept
    {
      return mNames != nullptr;
    }
    /** Since the first beat: unit-beats played from tracks, bone-beats covered, track lists sent (changes). */
    [[nodiscard]] std::uint64_t TotalTrackedUnits() const noexcept
    {
      return mTotalTrackedUnits;
    }
    [[nodiscard]] std::uint64_t TotalCoveredBones() const noexcept
    {
      return mTotalCoveredBones;
    }
    [[nodiscard]] std::uint64_t TotalTrackChanges() const noexcept
    {
      return mTotalTrackChanges;
    }
    /** Since the first beat: enabled animation manipulators not played as tracks (manipulator-beats), by why. */
    [[nodiscard]] std::uint64_t TotalSkippedTracks(
      const std::size_t why
    ) const noexcept
    {
      return why < mSkippedTracks.size() ? mSkippedTracks[why].load(std::memory_order_relaxed) : 0u;
    }

    /**
     * One view's lane: the units of `held` (ascending ids its client holds after this beat) with a pose; whole for a
     * unit not in `heldBefore` (last beat's), reset this beat, or with `fresh` (a client that holds nothing); else
     * this beat's changed bones, if any. From any thread between `Refresh` calls.
     */
    [[nodiscard]] bool EncodeView(
      std::span<const std::uint32_t> held,
      std::span<const std::uint32_t> heldBefore,
      bool fresh,
      wire::BitWriter& out
    ) const;

    /**
     * Plan WP8.2's check: a unit's bones as last sent (what every client in step with it holds), empty for none or an
     * id that isn't a unit this beat. From any thread between `Refresh` calls.
     */
    [[nodiscard]] std::span<const wire::SPoseBone> SentPose(std::uint32_t id) const noexcept;
    /** Plan WP8.5's check: a unit's covered bones as its clients hold them (empty: none). As `SentPose`. */
    [[nodiscard]] std::span<const std::uint8_t> SentCovered(std::uint32_t id) const noexcept;

    /** Plan WP8.2: a unit whose pose changes a client didn't get, and the beat since when. */
    struct SOwedPose
    {
      std::uint32_t id = 0;
      std::uint32_t since = 0;
      bool still = false; // plan WP8.5: the client's playback of it moves no bone (as it last held it)
    };
    /** Plan WP8.2: an owed unit this many beats old goes ahead of every camera-ordered one. */
    static constexpr std::uint32_t kOwedMaxBeats = 20;

    /**
     * Plan WP8.2, research/WP8.2-pose-budget.md: `EncodeView` within `budgetBytes` a beat. `priority` has a key per
     * `held` unit, lower first (the view's camera order). A unit left out becomes owed in `owed` (ascending ids,
     * this client's, kept between beats); an owed unit goes whole when it goes, which brings its client back in step
     * whatever it missed, and leaves `owed`. Order: units whose pose the client must drop, then owed units at least
     * `kOwedMaxBeats` old (oldest first), then by `priority`; with `srv_PoseStillFirst`, a unit whose tracks move its
     * bones while its client's playback of it moves none (no tracks: new to the view, started walking, or owed since;
     * or every track at step 0: it walks on after a pause) goes ahead of the owed ones, by `priority`, as its client
     * shows its limbs still until then while every other plays on what it holds; a unit that doesn't fit what's left
     * is left out and
     * the next tried (the lane's first goes even past the budget, so a big unit can't wait for good, and units the
     * client must drop always go). `budgetBytes` 0: `EncodeView`, and `owed` emptied.
     */
    [[nodiscard]] bool EncodeViewBudgeted(
      std::span<const std::uint32_t> held,
      std::span<const std::uint32_t> heldBefore,
      bool fresh,
      std::size_t budgetBytes,
      std::span<const float> priority,
      std::uint32_t beat,
      std::vector<SOwedPose>& owed,
      wire::BitWriter& out
    ) const;

    /** Units with a pose now (counted on asking); bones changed this beat. */
    [[nodiscard]] std::size_t PosedUnits() const noexcept;
    [[nodiscard]] std::size_t ChangedBones() const noexcept
    {
      return mChangedBones;
    }
    /** Since the first beat: bones changed, and beats. */
    [[nodiscard]] std::uint64_t TotalChangedBones() const noexcept
    {
      return mTotalChangedBones;
    }
    [[nodiscard]] std::uint64_t Beats() const noexcept
    {
      return mBeats;
    }
    /** Since the first beat: unit-beats read from the hook's marks (the rest were read whole or skipped). */
    [[nodiscard]] std::uint64_t TotalHookedUnits() const noexcept
    {
      return mTotalHookedUnits;
    }

  private:
    /** Beats over which every unit is read whole once anyway (catches what the hook can't see). */
    static constexpr std::uint32_t kSweepBeats = 16;
    /** A unit the hook marked: its marked bones' values move over. */
    static void TakeMarks(SUnit& unit);
    /** A unit read from the sim: new, or this beat's share of the sweep. */
    static void ReadUnit(SUnit& unit);
    /** Every bone of `pose` into `unit`, whole (new, or another skeleton). */
    static void ReadWhole(SUnit& unit, const moho::CAniPose& pose);
    /** Plan WP8.5: whether playing `tracks` moves no bone (none, or every one at step 0 without a ramp). */
    [[nodiscard]] static bool PlaybackStill(std::span<const STrack> tracks) noexcept;
    /** Plan WP8.5: whether `unit` is read with its tracks (it has some, or its actor an animation manipulator). */
    [[nodiscard]] bool WantsTracks(const SUnit& unit) const noexcept;
    /** Plan WP8.5: `ReadUnit` with the unit's tracks: every bone read, a covered one sent only when it flips. */
    void ReadUnitTracks(SUnit& unit, std::uint32_t beat);
    /** A unit's lane entry: whole, or this beat's changes (false: nothing to send). */
    [[nodiscard]] bool FillPose(const SUnit& unit, bool whole, wire::SUnitPose& pose) const;
    /** `moho::gAniPoseUpdatedHook`: marks the bones of a known actor's pose that changed. */
    static void OnPoseUpdated(const moho::CAniActor& actor);
    /** A unit leaves the hook's index (sim thread, between ticks). */
    void Unindex(SUnit& unit);
    /** `Refresh`'s two parts: this beat's units over last beat's, then every unit's pose read. */
    void Merge(std::span<const std::uint32_t> ids, std::span<moho::Entity* const> entities);
    void ReadAll(bool parallel);

    // Ascending ids. Each unit has its own address, so a beat whose units come and go moves only pointers.
    std::vector<std::unique_ptr<SUnit>> mUnits;
    std::vector<std::unique_ptr<SUnit>> mNext;
    std::unordered_map<const moho::CAniActor*, SHookState*> mByActor; // read by the hook during ticks
    bool mHooked = false;
    // #118: units the hook marked this tick (each once), so a beat visits only these, new units and a sweep share.
    std::vector<SUnit*> mMarked; // sized to the units before each tick
    std::atomic<std::size_t> mMarkedCount{0};
    std::vector<SUnit*> mNewUnits; // made by this beat's merge
    std::vector<SUnit*> mTouched;  // last beat's units with changes, to clear
    struct SWork
    {
      SUnit* unit;
      bool marked;
    };
    std::vector<SWork> mWork;
    bool mFirstRead = true;
    std::uint64_t mTotalHookedUnits = 0; // unit-beats whose bones came from the hook's marks
    wire::CSessionTableWriters* mNames = nullptr; // plan WP8.5: `EnableTracks`
    std::uint32_t mBeat = 0;                      // the beat of the last `Refresh` (tracks' origins count from it)
    std::atomic<std::uint64_t> mTrackedUnits{0};
    std::atomic<std::uint64_t> mCoveredBones{0};
    std::atomic<std::uint64_t> mTrackChanges{0};
    std::array<std::atomic<std::uint64_t>, 3> mSkippedTracks{}; // no frames, done (disabled on signal), masked
    std::uint64_t mTotalTrackedUnits = 0;
    std::uint64_t mTotalCoveredBones = 0;
    std::uint64_t mTotalTrackChanges = 0;
    std::size_t mChangedBones = 0;
    std::uint64_t mTotalChangedBones = 0;
    std::uint64_t mBeats = 0;
  };
} // namespace scfa::remote
