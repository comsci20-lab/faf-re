// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa-release-sign signs a release's release.json with the project's Ed25519 key, and checks the signature, with the
// same code and key the game and scfa-re-setup check it with (src/update/ReleaseSigning.h, issue #648):
//
//   RELEASE_SIGNING_KEY=<PEM> scfa-release-sign -in zips/release.json -out zips/release.json.sig
//   scfa-release-sign -verify -in zips/release.json -sig zips/release.json.sig
//
// The key comes from the environment variable named by -key-env (the release workflow's secret), never from a file in
// the repository. -verify checks against the release key compiled in; a signature that doesn't check is an error, so
// the workflow stops before it publishes a bad one.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "update/ReleaseSigning.h"

namespace
{
  int Fail(
    const std::string& text
  )
  {
    std::fprintf(stderr, "release-sign: %s\n", text.c_str());
    return 1;
  }

  bool ReadWhole(
    const std::string& path,
    std::string& out
  )
  {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      return false;
    }
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
  }
} // namespace

int main(
  const int argc,
  char** const argv
)
{
  std::string in;
  std::string out;
  std::string sigPath;
  std::string keyEnv = "RELEASE_SIGNING_KEY";
  bool verify = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg.starts_with("--")) {
      arg.erase(0, 1);
    }
    if (arg == "-verify") {
      verify = true;
      continue;
    }
    std::string* into = nullptr;
    if (arg == "-in") {
      into = &in;
    } else if (arg == "-out") {
      into = &out;
    } else if (arg == "-sig") {
      into = &sigPath;
    } else if (arg == "-key-env") {
      into = &keyEnv;
    }
    if (into == nullptr || i + 1 >= argc) {
      return Fail("unknown or incomplete argument " + std::string(argv[i]));
    }
    *into = argv[++i];
  }
  if (in.empty()) {
    return Fail("-in is required");
  }
  std::string data;
  if (!ReadWhole(in, data)) {
    return Fail("can't read " + in);
  }
  if (verify) {
    std::string signature;
    if (!ReadWhole(sigPath, signature)) {
      return Fail("can't read " + sigPath);
    }
    if (!moho::VerifyReleaseSignature(data, signature)) {
      return Fail(in + ": the signature doesn't match the release key");
    }
    std::printf("%s: the signature checks against the release key\n", in.c_str());
    return 0;
  }
  if (out.empty()) {
    return Fail("-out is required");
  }
  const char* const text = std::getenv(keyEnv.c_str());
  if (text == nullptr || *text == '\0') {
    return Fail(keyEnv + " is empty");
  }
  const auto seed = moho::ParseEd25519PrivateKeyPem(text);
  if (!seed) {
    return Fail("the key in " + keyEnv + ": " + seed.error());
  }
  if (moho::Ed25519PublicKey(*seed) != moho::kReleaseSigningKey) {
    return Fail("the key in " + keyEnv + " isn't the release key compiled into setup and the game");
  }
  const std::string signature = moho::SignEd25519(*seed, data);
  std::ofstream file(out, std::ios::binary | std::ios::trunc);
  file.write(signature.data(), static_cast<std::streamsize>(signature.size()));
  if (!file) {
    return Fail("unwritable: " + out);
  }
  std::printf("%s: signed into %s\n", in.c_str(), out.c_str());
  return 0;
}
