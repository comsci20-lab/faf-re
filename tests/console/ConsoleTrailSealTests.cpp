// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: sealed console lines (moho/console/ConsoleTrailSeal.h).
#include <gtest/gtest.h>

#include <string>

#include "moho/console/ConsoleTrailSeal.h"

using namespace moho::console_trail;

namespace
{
  constexpr char kSep = '\x1e';

  [[nodiscard]] LineSecret CountingSecret()
  {
    LineSecret secret{};
    for (std::size_t i = 0; i < secret.size(); ++i) {
      secret[i] = static_cast<std::uint8_t>(i);
    }
    return secret;
  }
} // namespace

TEST(
  ConsoleTrailSeal,
  NormalizeKeepsLettersAndDigitsLowerCase
)
{
  std::int32_t uid = 0;
  EXPECT_EQ(NormalizeLine("  Ab-C 0x1 !", uid), "abc0x1");
  EXPECT_EQ(uid, -1);
}

TEST(
  ConsoleTrailSeal,
  NormalizeTakesATrailingPlayerId
)
{
  std::int32_t uid = 0;
  EXPECT_EQ(NormalizeLine("Some Words @12345  ", uid), "somewords");
  EXPECT_EQ(uid, 12345);

  EXPECT_EQ(NormalizeLine("words @0", uid), "words0");
  EXPECT_EQ(uid, -1);
  EXPECT_EQ(NormalizeLine("words @2147483648", uid), "words2147483648");
  EXPECT_EQ(uid, -1);
  EXPECT_EQ(NormalizeLine("words @12a", uid), "words12a");
  EXPECT_EQ(uid, -1);
  EXPECT_EQ(NormalizeLine("words@2147483647", uid), "words");
  EXPECT_EQ(uid, 2147483647);
}

TEST(
  ConsoleTrailSeal,
  SealedTextOpensOnlyWithItsSecretAndStep
)
{
  LineSecret secret{};
  ASSERT_TRUE(DeriveLineSecret("testanswer", secret));
  LineSecret other{};
  ASSERT_TRUE(DeriveLineSecret("testanswes", other));
  EXPECT_NE(secret, other);

  const SealNonce nonce{1, 2, 3};
  SealMac mac{};
  const std::string text = std::string("1") + kSep + "before" + kSep + "with %UID% %CODE%" + kSep + "without";
  const std::vector<std::uint8_t> cipher = SealText(secret, 2, nonce, text, mac);

  std::string opened;
  EXPECT_FALSE(OpenText(other, SealedText{2, nonce, mac, cipher.data(), cipher.size()}, opened));
  EXPECT_FALSE(OpenText(secret, SealedText{1, nonce, mac, cipher.data(), cipher.size()}, opened));
  ASSERT_TRUE(OpenText(secret, SealedText{2, nonce, mac, cipher.data(), cipher.size()}, opened));
  EXPECT_EQ(opened, text);

  StepText parsed;
  ASSERT_TRUE(ParseStepText(opened, parsed));
  EXPECT_EQ(parsed.openUnix, 1);
  EXPECT_EQ(parsed.beforeOpen, "before");
  EXPECT_EQ(parsed.withUid, "with %UID% %CODE%");
  EXPECT_EQ(parsed.withoutUid, "without");
}

TEST(
  ConsoleTrailSeal,
  ParseRefusesTextsWithoutFourParts
)
{
  StepText parsed;
  EXPECT_FALSE(ParseStepText("12", parsed));
  EXPECT_FALSE(ParseStepText(std::string("12") + kSep + "a" + kSep + "b", parsed));
  EXPECT_FALSE(ParseStepText(std::string("1x") + kSep + "a" + kSep + "b" + kSep + "c", parsed));
}

TEST(
  ConsoleTrailSeal,
  ClaimCodeMatchesTheCheckerScript
)
{
  // Values from the claim checker's own BLAKE2b implementation (Python hashlib).
  EXPECT_EQ(ClaimCode(CountingSecret(), 1, 12345), "FWT1Q-63N8T");
  EXPECT_EQ(ClaimCode(CountingSecret(), 3, 2147483647), "548CA-KBQKA");
  EXPECT_NE(ClaimCode(CountingSecret(), 1, 12346), ClaimCode(CountingSecret(), 1, 12345));
}

TEST(
  ConsoleTrailSeal,
  ReplaceTokenReplacesEveryOccurrence
)
{
  std::string text = "%A% and %A%, %AA%";
  ReplaceToken(text, "%A%", "%A%x");
  EXPECT_EQ(text, "%A%x and %A%x, %AA%");
}
