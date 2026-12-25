// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// scfa-re-setup: which package to install, and its download with its checks (Setup.h).

#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <system_error>
#include <tuple>

#include "Setup.h"
#include "online/Json.h"
#include "update/FafGameFiles.h"
#include "update/Utf8Path.h"

namespace scfa::setup
{
  namespace
  {
    using scfa::online::JsonNode;

    constexpr char kSumsName[] = "SHA256SUMS.txt";
    /** Package names: scfa-engine-<tag><suffix>, and faf-engine-<tag><suffix> for releases before 2026-12-08. */
    constexpr char kPackagePrefix[] = "scfa-engine-";
    constexpr char kLegacyPackagePrefix[] = "faf-engine-";

    struct Asset
    {
      std::string name;
      std::string url;
      std::int64_t size = 0;
    };

    const Asset* FindAsset(
      const std::vector<Asset>& assets,
      const std::string& name
    )
    {
      for (const Asset& asset : assets) {
        if (asset.name == name) {
          return &asset;
        }
      }
      return nullptr;
    }

    /** A small document (a release's page, its sums, its release.json) from GitHub. */
    std::expected<std::string, std::string> GetSmall(
      const std::string& url
    )
    {
      const std::string headers =
        url.starts_with(CurrentHooks().githubApi) ? "Accept: application/vnd.github+json\r\n" : std::string();
      auto body = scfa::update::GetSmall(url, headers);
      if (!body && body.error().ends_with("HTTP 404")) {
        return std::unexpected(std::string("not found (404)"));
      }
      return body;
    }

    /** release.json's digest for the package: its tag must be the package's, and SHA256SUMS.txt must agree. */
    std::expected<void, std::string> TakeDigest(
      Package& p,
      const JsonNode& manifest
    )
    {
      if (const std::string tag = manifest.String("tag"); tag != p.tag) {
        return std::unexpected("release.json is for " + tag + ", the package for " + p.tag);
      }
      const auto sha = moho::ReleaseManifestSha256(manifest, p.name);
      if (!sha) {
        return std::unexpected(sha.error());
      }
      if (!p.sha256.empty() && p.sha256 != *sha) {
        return std::unexpected(std::string("release.json and ") + kSumsName + " disagree on " + p.name + "'s SHA-256");
      }
      p.sha256 = *sha;
      std::printf("The release's signed release.json checks against the release key.\n");
      return {};
    }
    /** True for the releases made before they were signed (2026.11.015 and older, and the first v1.x ones). */
    bool BeforeSignedReleases(
      const std::string& tag
    )
    {
      if (tag == "v1.0.1" || tag == "v1.1.1" || tag == "v1.1.2") {
        return true;
      }
      // "<year>.<month>.<number>", with "-nightly" after it or a fourth number: compared as numbers.
      int parts[3]{};
      const char* at = tag.data();
      const char* const end = at + tag.size();
      for (int i = 0; i < 3; ++i) {
        const auto [next, error] = std::from_chars(at, end, parts[i]);
        if (error != std::errc{} || parts[i] < 0 || (i < 2 && (next == end || *next != '.'))) {
          return false;
        }
        at = i < 2 ? next + 1 : next;
      }
      return std::tie(parts[0], parts[1], parts[2]) < std::make_tuple(2026, 11, 16);
    }
  } // namespace

  std::optional<std::string> TagFromName(
    const std::string_view name,
    const std::string_view suffix
  )
  {
    if (!name.ends_with(suffix)) {
      return std::nullopt;
    }
    for (const std::string_view prefix : {std::string_view(kPackagePrefix), std::string_view(kLegacyPackagePrefix)}) {
      if (name.starts_with(prefix)) {
        const std::string_view tag = name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
        if (name.size() < prefix.size() + suffix.size() || tag.empty()) {
          return std::nullopt;
        }
        return std::string(tag);
      }
    }
    return std::nullopt;
  }

  std::map<std::string, std::string> ParseSums(
    const std::string_view text
  )
  {
    std::map<std::string, std::string> out;
    std::size_t at = 0;
    while (at < text.size()) {
      std::size_t end = text.find('\n', at);
      if (end == std::string_view::npos) {
        end = text.size();
      }
      std::vector<std::string> fields;
      std::string field;
      for (const char c : text.substr(at, end - at)) {
        if (c == ' ' || c == '\t' || c == '\r') {
          if (!field.empty()) {
            fields.push_back(std::move(field));
            field.clear();
          }
        } else {
          field.push_back(c);
        }
      }
      if (!field.empty()) {
        fields.push_back(std::move(field));
      }
      at = end + 1;
      if (
        fields.size() != 2 || fields[0].size() != 64 ||
        fields[0].find_first_not_of("0123456789abcdefABCDEF") != std::string::npos
      ) {
        continue;
      }
      std::string name = fields[1];
      if (name.starts_with('*')) {
        name.erase(0, 1);
      }
      out[name] = scfa::update::Lower(fields[0]);
    }
    return out;
  }

  std::expected<Package, std::string> LocalPackage(
    const System& system,
    const std::filesystem::path& path
  )
  {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error) {
      return std::unexpected(moho::PathToUtf8(path) + ": " + error.message());
    }
    const std::string name = moho::PathToUtf8(path.filename());
    const auto tag = TagFromName(name, system.assetSuffix);
    if (!tag) {
      return std::unexpected(
        name + " isn't a package for this system (expected " + kPackagePrefix + "<version>" + system.assetSuffix + ")"
      );
    }
    Package p;
    p.tag = *tag;
    p.name = name;
    p.file = path;
    p.size = static_cast<std::int64_t>(size);
    const std::filesystem::path sums = path.parent_path() / kSumsName;
    if (FileExists(sums)) {
      const auto digests = ParseSums(ReadFile(sums));
      const auto found = digests.find(name);
      if (found == digests.end()) {
        return std::unexpected(std::string(kSumsName) + " next to the package doesn't list " + name);
      }
      p.sha256 = found->second;
    } else {
      std::printf(
        "\nNo %s next to %s: the package can't be checked against the release's checksums.\n", kSumsName, name.c_str()
      );
    }
    return p;
  }

  std::expected<void, std::string> ApplyManifest(
    Package& package,
    const std::filesystem::path& path
  )
  {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
      return std::unexpected(moho::PathToUtf8(path) + " is unreadable");
    }
    std::filesystem::path sigPath = path;
    sigPath += ".sig";
    if (!std::filesystem::is_regular_file(sigPath, error)) {
      return std::unexpected("no signature next to " + moho::PathToUtf8(path.filename()));
    }
    const std::string data = ReadFile(path);
    const std::string sig = ReadFile(sigPath);
    const auto manifest = moho::CheckReleaseManifest(data, sig, CurrentHooks().releaseKey);
    if (!manifest) {
      return std::unexpected(manifest.error());
    }
    if (const auto taken = TakeDigest(package, *manifest); !taken) {
      return taken;
    }
    package.manifest = data;
    package.manifestSig = sig;
    return {};
  }

  std::expected<Package, std::string> ResolvePackage(
    const System& system,
    const Options& options
  )
  {
    if (!options.package.empty()) {
      return LocalPackage(system, moho::PathFromUtf8(options.package));
    }
    const Hooks& hooks = CurrentHooks();
    std::string what = "newest release";
    std::string endpoint = hooks.githubApi + "/releases/latest";
    if (!options.tag.empty()) {
      what = "release " + options.tag;
      endpoint = hooks.githubApi + "/releases/tags/" + options.tag;
    }
    std::printf("\nLooking up the %s on GitHub...\n", what.c_str());
    const auto page = GetSmall(endpoint);
    std::expected<JsonNode, std::string> release = std::unexpected(page ? std::string() : page.error());
    if (page) {
      release = scfa::online::ParseJson(*page);
    }
    if (!release) {
      return std::unexpected("can't read the " + what + ": " + release.error());
    }
    const std::string tag = release->String("tag_name");
    std::vector<Asset> assets;
    if (const JsonNode* const list = release->Get("assets"); list != nullptr && list->kind == JsonNode::Kind::Array) {
      for (const JsonNode& item : list->items) {
        assets.push_back(
          {item.String("name"), item.String("browser_download_url"), static_cast<std::int64_t>(item.Number("size"))}
        );
      }
    }
    // Releases since 2026-12-08 name their packages scfa-engine-<tag>; older ones faf-engine-<tag>.
    std::string name = kPackagePrefix + tag + system.assetSuffix;
    const Asset* asset = FindAsset(assets, name);
    if (asset == nullptr) {
      if (const Asset* old = FindAsset(assets, kLegacyPackagePrefix + tag + system.assetSuffix); old != nullptr) {
        name = old->name;
        asset = old;
      }
    }
    if (asset == nullptr) {
      return std::unexpected("release " + tag + " has no " + name);
    }
    const Asset* const sums = FindAsset(assets, kSumsName);
    if (sums == nullptr) {
      return std::unexpected("release " + tag + " has no " + kSumsName + " to check the download against");
    }
    const auto sumsText = GetSmall(sums->url);
    if (!sumsText) {
      return std::unexpected(std::string("can't read ") + kSumsName + ": " + sumsText.error());
    }
    const auto digests = ParseSums(*sumsText);
    const auto digest = digests.find(name);
    if (digest == digests.end()) {
      return std::unexpected(std::string(kSumsName) + " of release " + tag + " doesn't list " + name);
    }
    std::printf("Found %s (%lld MB).\n", tag.c_str(), static_cast<long long>(asset->size >> 20));
    Package p;
    p.tag = tag;
    p.name = name;
    p.url = asset->url;
    p.size = asset->size;
    p.sha256 = digest->second;
    // Every release since 2026.11.016 carries a signed release.json, which must check. An older one has none; it is
    // taken only when the player asked for that very version.
    const Asset* const manifestAsset = FindAsset(assets, "release.json");
    const Asset* const sigAsset = FindAsset(assets, "release.json.sig");
    if (manifestAsset == nullptr || sigAsset == nullptr) {
      if (options.tag.empty() || options.tag != tag || !BeforeSignedReleases(tag)) {
        return std::unexpected(
          "release " + tag + " isn't signed (no release.json with its signature), so it isn't installed"
        );
      }
      std::printf("Releases this old aren't signed: only its checksum can be checked.\n");
    } else {
      const auto data = GetSmall(manifestAsset->url);
      if (!data) {
        return std::unexpected("can't read release.json: " + data.error());
      }
      const auto signature = GetSmall(sigAsset->url);
      if (!signature) {
        return std::unexpected("can't read release.json.sig: " + signature.error());
      }
      const auto manifest = moho::CheckReleaseManifest(*data, *signature, hooks.releaseKey);
      if (!manifest) {
        return std::unexpected(manifest.error());
      }
      if (const auto taken = TakeDigest(p, *manifest); !taken) {
        return std::unexpected(taken.error());
      }
      p.manifest = *data;
      p.manifestSig = *signature;
    }
    return p;
  }

  std::expected<std::pair<std::filesystem::path, bool>, std::string> FetchPackage(
    const Package& p,
    const std::filesystem::path& dir
  )
  {
    if (p.url.empty()) {
      if (!p.sha256.empty()) {
        const std::string got = scfa::update::FileSha256(p.file);
        if (got.empty()) {
          return std::unexpected(moho::PathToUtf8(p.file) + " is unreadable");
        }
        if (got != p.sha256) {
          return std::unexpected(p.name + " doesn't match its checksum (got " + got + ", expected " + p.sha256 + ")");
        }
        std::printf("Checksum matches.\n");
      }
      return std::make_pair(p.file, false);
    }
    // Into a file of its own name, whose part survives the network (ResumableDownload.h): a run that gave up goes on
    // from it.
    const std::filesystem::path target = dir / moho::PathFromUtf8(".scfa-re-setup-download-" + p.name);
    std::printf("Downloading %s\n", p.name.c_str());
    std::atomic<std::uint64_t> received{0};
    std::atomic<std::uint64_t> total{0};
    long long shown = -1;
    moho::DownloadWatch watch;
    watch.received = &received;
    watch.total = &total;
    // Progress after each wait and once the try is over; the part's size says how far it got.
    const auto progress = [&] {
      const std::uint64_t whole = total.load() > 0 ? total.load() : static_cast<std::uint64_t>(p.size);
      if (whole > 0) {
        const long long pct = static_cast<long long>(received.load() * 100 / whole);
        if (pct != shown) {
          shown = pct;
          std::printf(
            "\r  %3lld %%  %llu of %llu MB",
            pct,
            static_cast<unsigned long long>(received.load() >> 20),
            static_cast<unsigned long long>(whole >> 20)
          );
          std::fflush(stdout);
        }
      }
    };
    watch.waiting = [&](const std::string& why, const std::chrono::steady_clock::time_point next) {
      progress();
      if (!why.empty()) {
        const auto seconds =
          std::chrono::duration_cast<std::chrono::seconds>(next - std::chrono::steady_clock::now()).count() + 1;
        std::printf(
          "\n    %s: %s; trying again in %lld s, going on from what came...\n",
          p.name.c_str(),
          why.c_str(),
          static_cast<long long>(seconds)
        );
      }
    };
    platform::http::Call call;
    call.url = p.url;
    // The size the release lists is part of what is checked: a download of another length is another file.
    const auto done = scfa::update::DownloadChecked(
      call, target, p.sha256, {}, watch, CurrentHooks().download, [](const std::string& line) {
      std::printf("\n    %s\n", line.c_str());
    }
    );
    progress();
    std::printf("\n");
    if (!done) {
      return std::unexpected("download failed: " + done.error().message);
    }
    std::error_code error;
    if (p.size > 0 && static_cast<std::int64_t>(std::filesystem::file_size(target, error)) != p.size) {
      std::filesystem::remove(target, error);
      return std::unexpected("download failed: " + p.name + " has another size than the release lists");
    }
    std::printf("Checksum matches.\n");
    return std::make_pair(target, true);
  }
} // namespace scfa::setup
