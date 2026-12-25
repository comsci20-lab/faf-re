// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: lines the console doesn't know are tried
// against the sealed texts below (ConsoleTrailSeal.h). Client only.
#include <chrono>
#include <cstdint>
#include <ctime>
#include <string>

#include "moho/console/CConCommand.h"
#include "moho/console/ConsoleTrailSeal.h"

namespace
{
  using namespace moho::console_trail;

#include "moho/console/ConsoleTrailSealed.inc"

  constexpr std::size_t kShortestLine = 4u;
  constexpr std::size_t kLongestLine = 48u;
  constexpr auto kTryInterval = std::chrono::milliseconds(400);

  void PrintLines(
    const std::string& text
  )
  {
    std::size_t start = 0;
    while (start <= text.size()) {
      const std::size_t end = text.find('\n', start);
      const std::string line = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
      moho::CON_Printf("%s", line.c_str());
      if (end == std::string::npos) {
        break;
      }
      start = end + 1u;
    }
  }

  void ShowStep(
    const LineSecret& secret,
    const std::uint8_t step,
    StepText& text,
    std::int32_t uid
  )
  {
    const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
    if (now < text.openUnix) {
      const std::int64_t left = text.openUnix - now;
      ReplaceToken(text.beforeOpen, "%DAYS%", std::to_string(left / 86400));
      ReplaceToken(text.beforeOpen, "%HOURS%", std::to_string((left % 86400) / 3600));
      PrintLines(text.beforeOpen);
      return;
    }

    if (uid <= 0) {
      PrintLines(text.withoutUid);
      return;
    }
    ReplaceToken(text.withUid, "%UID%", std::to_string(uid));
    ReplaceToken(text.withUid, "%CODE%", ClaimCode(secret, step, uid));
    PrintLines(text.withUid);
  }

  bool TryLine(
    const fa::vector<fa::string>& tokens
  )
  {
    std::string line;
    for (const fa::string& token : tokens) {
      if (!line.empty()) {
        line.push_back(' ');
      }
      line.append(token.c_str());
    }

    std::int32_t uid = -1;
    const std::string normalized = NormalizeLine(line, uid);
    if (normalized.size() < kShortestLine || normalized.size() > kLongestLine) {
      return false;
    }

    // Scripts that run unknown commands in a loop pay the slow check at most this often.
    static std::chrono::steady_clock::time_point lastTry{};
    const auto now = std::chrono::steady_clock::now();
    if (lastTry != std::chrono::steady_clock::time_point{} && now - lastTry < kTryInterval) {
      return false;
    }
    lastTry = now;

    LineSecret secret{};
    if (!DeriveLineSecret(normalized, secret)) {
      return false;
    }

    bool taken = false;
    for (const SealedText& sealed : kSealedTexts) {
      std::string opened;
      StepText text;
      if (OpenText(secret, sealed, opened) && ParseStepText(opened, text)) {
        ShowStep(secret, sealed.step, text, uid);
        taken = true;
        break;
      }
    }
    WipeSecret(secret);
    return taken;
  }

  [[maybe_unused]] const bool kRegistered = (moho::CON_SetUnknownCommandHandler(&TryLine), true);
} // namespace
