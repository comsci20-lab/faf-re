// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <memory>
#include <stop_token>
#include <string_view>
#include <string>

namespace moho
{
  /** Windows only. A single local speech helper, used by the chat reader thread, never the simulation. */
  class KokoroVoice
  {
  public:
    KokoroVoice();
    ~KokoroVoice();
    static bool Installed();
    static std::string Dictation(std::string_view command, bool speaking);
    bool Speak(std::string_view text, int voice, int volume, int rate, std::stop_token stop);

  private:
    struct Process;
    std::unique_ptr<Process> mProcess;
  };
} // namespace moho
