// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "moho/render/camera/VTransform.h"

// Engine addition, server mode (plan WP8.5, stage B): a unit's animations played from a few numbers instead of sent
// bone by bone. The server's pose lane names each animation a unit's animation manipulators play (the path, looping,
// overwrite mode), its time at an origin beat and its step a beat; the client plays them itself with this code, and
// the server plays them with the same code to find the bones the client's playback gets right (those it doesn't
// send). `PlayTracks` is `CAniPose::UpdateBones` followed by each track as `CAnimationManipulator::ManipulatorUpdate`
// (0x0063FDD0) samples its clip, with a manipulator's whole bone mask on; it writes plain transforms, so neither side
// makes a pose to play.

namespace moho
{
  class CAniSkel;
  class RScaResource;
} // namespace moho

namespace scfa::remote
{
  /**
   * `srv_PoseTracks` (the server's and headless' `--pose-tracks <0|1>`, default 1): whether a server's pose lanes
   * name the units' animations for the clients to play (stage B) or send every changed bone (stage A only). Read
   * when the views start.
   */
  [[nodiscard]] bool PoseTracksSwitch() noexcept;
  void SetPoseTracksSwitch(bool on) noexcept;

  /**
   * `srv_PoseStillFirst` (the server's and headless' `--pose-still-first <0|1>`, default 1): under a pose budget,
   * whether a unit whose tracks move its bones while its client's playback moves none (no tracks: new to the view,
   * started walking, or left out since; or every track at step 0: it walks on after a pause) goes ahead of the owed
   * units and of every change to a unit the client already plays. Read each beat.
   */
  [[nodiscard]] bool PoseStillFirstSwitch() noexcept;
  void SetPoseStillFirstSwitch(bool on) noexcept;

  /** An animation bound to a skeleton, as `CAnimationManipulator::SetAnimationResource` binds it. */
  struct SAnimBinding
  {
    std::shared_ptr<moho::RScaResource> resource;
    std::vector<std::int32_t> trackBones; // the skeleton bone of each of the clip's tracks, -1 for none
    std::uint32_t frames = 0;
    float duration = 0.0f;

    /** A clip with frames: one that writes bones. */
    [[nodiscard]] bool Plays() const noexcept
    {
      return resource != nullptr && frames != 0u;
    }
  };

  /** `resource` (may be null) bound to `skeleton`'s bones by the clip's bone names. */
  [[nodiscard]] SAnimBinding
  BindAnimation(std::shared_ptr<moho::RScaResource> resource, const moho::CAniSkel& skeleton);

  /** A clip's length in seconds, 0 without a clip. */
  [[nodiscard]] float AnimationDuration(const moho::RScaResource* resource) noexcept;

  /** Beats a track's `ramp` keeps changing its step for (a unit speeding up or slowing down for about a second). */
  inline constexpr std::uint32_t kTrackRampBeats = 10;

  /**
   * The animation time `beats` beats after `time`: the k-th beat steps `step + ramp * min(k, kTrackRampBeats)`
   * seconds, kept inside the clip as the manipulator keeps it (wrapped when looping, else held between 0 and
   * `duration`). Server and client call this alike.
   */
  [[nodiscard]] float
  TrackTimeAt(float time, float step, float ramp, std::uint32_t beats, bool looping, float duration) noexcept;

  /** One track to play: an animation, how it plays, and its time this beat. */
  struct SPlayedTrack
  {
    const SAnimBinding* binding = nullptr;
    bool looping = false;
    bool overwrite = false;
    float time = 0.0f;
  };

  /**
   * `skeleton`'s rest pose with `scale` (as `CAniPose::UpdateBones`) into `bones`, then each track in order sampled
   * over it. `written[i]` becomes 1 for each bone a track wrote (the rest is left as it was). `bones` and `written`
   * are a pose's bones, which may be more than the skeleton's (those keep the identity).
   */
  void PlayTracks(
    const moho::CAniSkel& skeleton,
    float scale,
    std::span<const SPlayedTrack> tracks,
    std::span<moho::VTransform> bones,
    std::span<std::uint8_t> written
  );

  /**
   * Engine addition (the client's walk lead, docs/CLIENT_SERVER.md "Own units on the client"): moves a looping
   * relative track on `bones` (a pose's local transforms) from `fromTime` to `toTime`. Each bone the clip names takes
   * off the track's relative key at `fromTime` (nothing to take off when `fromTime` is negative: the bones don't hold
   * the track) and takes the one at `toTime`, layered as `PlayTracks` layers a relative track. `written[i]` becomes 1
   * for each bone it changed.
   */
  void ShiftLoopingTrack(
    const moho::CAniSkel& skeleton,
    float scale,
    const SAnimBinding& binding,
    float fromTime,
    float toTime,
    std::span<moho::VTransform> bones,
    std::span<std::uint8_t> written
  );
} // namespace scfa::remote
