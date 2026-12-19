// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Added in our engine implementation (issue #650): see MapGenerator.h.

#include "moho/app/MapGenerator.h"

#include <cctype>

#include "online/Json.h"

namespace
{
  constexpr std::string_view kPrefix = "neroxis_map_generator_";

  /** One to three digits at `at`, moved past; the number, or -1. */
  int ReadNumber(
    const std::string_view text,
    std::size_t& at
  )
  {
    const std::size_t start = at;
    int value = 0;
    while (at < text.size() && at - start < 3 && std::isdigit(static_cast<unsigned char>(text[at])) != 0) {
      value = value * 10 + (text[at] - '0');
      ++at;
    }
    return at == start ? -1 : value;
  }

  /** A UTF-8 path as std::filesystem takes it (a narrow string is the ANSI code page's on Windows). */
  std::filesystem::path FromUtf8(
    const std::string& text
  )
  {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
  }
} // namespace

std::optional<moho::mapgen::GeneratedMapName> moho::mapgen::ParseGeneratedMapName(
  const std::string_view folder
)
{
  if (folder.size() <= kPrefix.size() || folder.size() > 200) {
    return std::nullopt;
  }
  for (std::size_t i = 0; i < kPrefix.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(folder[i])) != kPrefix[i]) {
      return std::nullopt;
    }
  }
  std::size_t at = kPrefix.size();
  GeneratedMapName map;
  for (int part = 0; part < 3; ++part) {
    const int number = ReadNumber(folder, at);
    // A fourth digit makes it no version at all, as FAF's client's pattern reads it.
    if (number < 0 || (at < folder.size() && std::isdigit(static_cast<unsigned char>(folder[at])) != 0)) {
      return std::nullopt;
    }
    if (part == 0) {
      map.major = number;
    }
    const char end = part < 2 ? '.' : '_';
    if (at >= folder.size() || folder[at] != end) {
      return std::nullopt;
    }
    ++at;
  }
  map.version = std::string(folder.substr(kPrefix.size(), at - 1 - kPrefix.size()));
  if (at >= folder.size()) {
    return std::nullopt; // nothing after the version: no map to make
  }
  for (; at < folder.size(); ++at) {
    const unsigned char c = static_cast<unsigned char>(folder[at]);
    if (std::isalnum(c) == 0 && c != '_' && c != '-') {
      return std::nullopt;
    }
  }
  return map;
}

bool moho::mapgen::SupportedGenerator(
  const GeneratedMapName& map
)
{
  return map.major == 1;
}

std::string moho::mapgen::GeneratorFileName(
  const std::string_view version
)
{
  return "MapGenerator_" + std::string(version) + ".jar";
}

std::string moho::mapgen::GeneratorUrl(
  const std::string_view version
)
{
  return "https://github.com/FAForever/Neroxis-Map-Generator/releases/download/" + std::string(version) +
    "/NeroxisGen_" + std::string(version) + ".jar";
}

std::vector<std::filesystem::path> moho::mapgen::JavaCandidates(
  const JavaPlaces& places
)
{
  const char* const program = places.windows ? "java.exe" : "java";
  std::vector<std::filesystem::path> candidates;
  for (const std::filesystem::path& client : places.fafClientFolders) {
    if (!client.empty()) {
      candidates.push_back(client / "jre" / "bin" / program);
    }
  }
  if (!places.ownJava.empty()) {
    candidates.push_back(places.ownJava / "bin" / program);
  }
  if (!places.javaHome.empty()) {
    candidates.push_back(FromUtf8(places.javaHome) / "bin" / program);
  }
  const char separator = places.windows ? ';' : ':';
  std::size_t begin = 0;
  while (begin <= places.path.size()) {
    std::size_t end = places.path.find(separator, begin);
    if (end == std::string::npos) {
      end = places.path.size();
    }
    std::string folder = places.path.substr(begin, end - begin);
    // Windows lets a PATH entry be quoted.
    if (folder.size() >= 2 && folder.front() == '"' && folder.back() == '"') {
      folder = folder.substr(1, folder.size() - 2);
    }
    if (!folder.empty()) {
      candidates.push_back(FromUtf8(folder) / program);
    }
    begin = end + 1;
  }
  return candidates;
}

std::string moho::mapgen::JavaAssetsUrl(
  const std::string_view os,
  const std::string_view arch
)
{
  return "https://api.adoptium.net/v3/assets/latest/25/hotspot?architecture=" + std::string(arch) +
    "&image_type=jre&os=" + std::string(os) + "&vendor=eclipse";
}

std::expected<moho::mapgen::JavaPackage, std::string> moho::mapgen::ReadJavaPackage(
  const scfa::online::JsonNode& answer
)
{
  if (answer.kind != scfa::online::JsonNode::Kind::Array || answer.items.empty()) {
    return std::unexpected(std::string("Adoptium lists no Java package for this system"));
  }
  const scfa::online::JsonNode& asset = answer.items.front();
  const scfa::online::JsonNode* const binary = asset.Get("binary");
  const scfa::online::JsonNode* const package = binary != nullptr ? binary->Get("package") : nullptr;
  if (package == nullptr) {
    return std::unexpected(std::string("Adoptium's answer has no package"));
  }
  JavaPackage found;
  found.link = package->String("link");
  found.sha256 = package->String("checksum");
  found.name = package->String("name");
  found.release = asset.String("release_name");
  for (char& c : found.sha256) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  // Only Adoptium's own GitHub releases, a .zip, and a whole SHA-256 to check it against.
  const bool fromAdoptium = found.link.rfind("https://github.com/adoptium/", 0) == 0;
  const bool zip = found.name.size() > 4 && found.name.ends_with(".zip");
  const bool sha = found.sha256.size() == 64 && found.sha256.find_first_not_of("0123456789abcdef") == std::string::npos;
  if (!fromAdoptium || !zip || !sha) {
    return std::unexpected("Adoptium's package " + found.name + " can't be used here");
  }
  return found;
}

int moho::mapgen::ClassFileJava(
  const std::string_view bytes
)
{
  // A class file starts CA FE BA BE, then the minor and the major version; major 52 is Java 8, each Java adds one.
  if (
    bytes.size() < 8 || static_cast<unsigned char>(bytes[0]) != 0xCA || static_cast<unsigned char>(bytes[1]) != 0xFE ||
    static_cast<unsigned char>(bytes[2]) != 0xBA || static_cast<unsigned char>(bytes[3]) != 0xBE
  ) {
    return 0;
  }
  const int major = (static_cast<unsigned char>(bytes[6]) << 8) | static_cast<unsigned char>(bytes[7]);
  return major > 44 ? major - 44 : 0;
}

int moho::mapgen::JavaVersionOf(
  const std::string_view output
)
{
  const std::size_t at = output.find("version \"");
  if (at == std::string_view::npos) {
    return 0;
  }
  std::size_t i = at + 9;
  int first = 0;
  int digits = 0;
  while (i < output.size() && std::isdigit(static_cast<unsigned char>(output[i])) != 0 && digits < 4) {
    first = first * 10 + (output[i] - '0');
    ++i;
    ++digits;
  }
  if (digits == 0) {
    return 0;
  }
  // Up to Java 8 the version was 1.<n>.
  if (first == 1 && i + 1 < output.size() && output[i] == '.') {
    int second = 0;
    ++i;
    digits = 0;
    while (i < output.size() && std::isdigit(static_cast<unsigned char>(output[i])) != 0 && digits < 4) {
      second = second * 10 + (output[i] - '0');
      ++i;
      ++digits;
    }
    return digits == 0 ? 0 : second;
  }
  return first;
}
