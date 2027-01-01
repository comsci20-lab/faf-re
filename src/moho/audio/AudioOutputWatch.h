// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
#include <cstdint>
#include <memory>
#include <string_view>

namespace moho
{
  struct SoundConfiguration;
  struct AudioEngineImpl;
  class AudioEngine;

  /** A removal can arrive without a new default, including on a multimedia-only endpoint. */
  [[nodiscard]] inline bool IsWatchedOutput(
    const std::wstring_view id,
    const std::wstring_view console,
    const std::wstring_view multimedia
  )
  {
    return !id.empty() && (id == console || id == multimedia);
  }

  /** Main-thread ownership of at most one XACT rebuild, even if the old driver never returns. */
  class AudioOutputRebuilder
  {
  public:
    using Rebuild = bool (*)(AudioEngineImpl&, SoundConfiguration&, bool);

    AudioOutputRebuilder() = default;
    AudioOutputRebuilder(const AudioOutputRebuilder&) = delete;
    AudioOutputRebuilder& operator=(const AudioOutputRebuilder&) = delete;
    ~AudioOutputRebuilder();
    [[nodiscard]] bool Pending() const
    {
      return mJob != nullptr;
    }
    void Forget(const AudioEngine* owner);
    void
    Update(SoundConfiguration& configuration, std::uint64_t now, std::uint32_t changes, bool lost, Rebuild rebuild);

  private:
    struct Job;
    std::shared_ptr<Job> mJob;
    std::uint32_t mChanges = 0;
    std::uint64_t mStartAfter = 0;
    bool mRunning = false;
    bool mPending = false;
    bool mAll = false;
  };

  /** A new sound must not permanently cache a missing bank while engines are detached. */
  [[nodiscard]] bool SND_OutputRecovering();

  /**
   * Added in our engine implementation: counts changes of Windows' default sound output (the
   * default render endpoint for games and media changed, or the one in use was disabled or
   * removed), so `SND_RecoverOutput` can rebuild XACT on the new output. XACT 2 keeps playing
   * on the device it opened at startup; the original game kept doing that until it was
   * restarted, and went silent when that device was unplugged.
   *
   * Windows calls it on its own threads; `Changes` is read from the main thread.
   */
  class AudioOutputWatch
  {
  public:
    /**
     * Registers with Windows' device enumerator; null (logged) when that fails.
     */
    static AudioOutputWatch* Start();

    /**
     * How many output changes Windows has reported so far.
     */
    [[nodiscard]] virtual std::uint32_t Changes() const = 0;

  protected:
    AudioOutputWatch() = default;
    ~AudioOutputWatch() = default;
  };
} // namespace moho
#endif
