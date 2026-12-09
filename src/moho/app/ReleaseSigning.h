// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition: the key that signs this engine's releases, and the check of a release's release.json against it.
//
// The release workflow writes release.json (tools/release/release_manifest.py: the release's files with their
// SHA-256, and the FAF game versions it was tested on) and signs it with the project's Ed25519 key
// (tools/cmd/release-sign), publishing the 64-byte signature as release.json.sig. The game's updater
// (moho/app/LauncherUpdates.cpp) installs a release by itself only when that signature checks against this key, so a
// file someone else put on the release page never runs. scfa-re-setup has the same key (tools/releasesig), and
// tools/releasesig's test checks that both match tools/release/release-signing.pub.pem.

#include <array>
#include <cstdint>
#include <string_view>

#include "monocypher-ed25519.h"

namespace moho
{
  /// The release signing key's public half (Ed25519, SHA-512).
  inline constexpr std::array<std::uint8_t, 32> kReleaseSigningKey = {
    0x1b, 0x07, 0xb6, 0xdd, 0x80, 0xf0, 0xea, 0x08, 0x36, 0x7d, 0xd5, 0x95, 0xf6, 0x1a, 0x64, 0x39,
    0xb6, 0x92, 0xc2, 0xe7, 0x08, 0x69, 0xb5, 0x51, 0xe8, 0x83, 0x30, 0x90, 0x67, 0x44, 0x3f, 0x3c,
  };

  /** Whether `signature` (64 bytes) is the release key's signature of `data`. */
  [[nodiscard]] inline bool VerifyReleaseSignature(
    const std::string_view data,
    const std::string_view signature
  ) noexcept
  {
    if (signature.size() != 64) {
      return false;
    }
    return crypto_ed25519_check(
             reinterpret_cast<const std::uint8_t*>(signature.data()),
             kReleaseSigningKey.data(),
             reinterpret_cast<const std::uint8_t*>(data.data()),
             data.size()
           ) == 0;
  }
} // namespace moho
