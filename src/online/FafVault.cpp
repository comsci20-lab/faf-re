// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (in-game launcher plan, WP5/WP6): FAF's replay and mod vaults
// (online/FafVault.h).

#include "online/FafVault.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <utility>

#include "online/Url.h"

namespace scfa::online
{
  namespace
  {
    /**
     * The `included` resources of a JSON:API answer, by "type/id".
     */
    using Included = std::map<std::string, const JsonNode*>;

    Included IndexIncluded(
      const JsonNode& root
    )
    {
      Included out;
      if (
        const JsonNode* const included = root.Get("included");
        included != nullptr && included->kind == JsonNode::Kind::Array
      ) {
        for (const JsonNode& item : included->items) {
          out[item.String("type") + "/" + item.String("id")] = &item;
        }
      }
      return out;
    }

    /**
     * A resource's to-one relationship, resolved through `included`; null when absent.
     */
    const JsonNode* One(
      const JsonNode& resource,
      const char* const name,
      const Included& included
    )
    {
      const JsonNode* const relationships = resource.Get("relationships");
      const JsonNode* const relation = relationships != nullptr ? relationships->Get(name) : nullptr;
      const JsonNode* const data = relation != nullptr ? relation->Get("data") : nullptr;
      if (data == nullptr || data->kind != JsonNode::Kind::Object) {
        return nullptr;
      }
      const auto found = included.find(data->String("type") + "/" + data->String("id"));
      return found != included.end() ? found->second : nullptr;
    }

    /**
     * A resource's to-many relationship, resolved through `included` (those it lists that are there).
     */
    std::vector<const JsonNode*> Many(
      const JsonNode& resource,
      const char* const name,
      const Included& included
    )
    {
      std::vector<const JsonNode*> out;
      const JsonNode* const relationships = resource.Get("relationships");
      const JsonNode* const relation = relationships != nullptr ? relationships->Get(name) : nullptr;
      const JsonNode* const data = relation != nullptr ? relation->Get("data") : nullptr;
      if (data == nullptr || data->kind != JsonNode::Kind::Array) {
        return out;
      }
      for (const JsonNode& item : data->items) {
        const auto found = included.find(item.String("type") + "/" + item.String("id"));
        if (found != included.end()) {
          out.push_back(found->second);
        }
      }
      return out;
    }

    const JsonNode& Attributes(
      const JsonNode* const resource
    )
    {
      static const JsonNode kNone;
      const JsonNode* const attributes = resource != nullptr ? resource->Get("attributes") : nullptr;
      return attributes != nullptr ? *attributes : kNone;
    }

    /**
     * A member that may be a number or a text holding one.
     */
    double NumberOf(
      const JsonNode& node,
      const char* const key,
      const double fallback
    )
    {
      const JsonNode* const value = node.Get(key);
      if (value == nullptr) {
        return fallback;
      }
      if (value->kind == JsonNode::Kind::Number) {
        return value->number;
      }
      if (value->kind == JsonNode::Kind::String && !value->text.empty()) {
        return std::atof(value->text.c_str());
      }
      return fallback;
    }

    bool HasNumber(
      const JsonNode& node,
      const char* const key
    )
    {
      const JsonNode* const value = node.Get(key);
      return value != nullptr && value->kind == JsonNode::Kind::Number;
    }

    std::expected<JsonNode, std::string> ReadRoot(
      const std::string& body,
      VaultPage* const page
    )
    {
      auto root = ParseJson(body);
      if (!root || root->kind != JsonNode::Kind::Object) {
        return std::unexpected(std::string("FAF's API answered with something that isn't JSON"));
      }
      if (
        const JsonNode* const errors = root->Get("errors");
        errors != nullptr && errors->kind == JsonNode::Kind::Array && !errors->items.empty()
      ) {
        const JsonNode& first = errors->items.front();
        std::string why = first.String("detail");
        if (why.empty()) {
          why = first.String("title");
        }
        return std::unexpected("FAF's API refused the search: " + (why.empty() ? std::string("no reason") : why));
      }
      const JsonNode* const data = root->Get("data");
      if (data == nullptr || data->kind != JsonNode::Kind::Array) {
        return std::unexpected(std::string("FAF's API answered without a list"));
      }
      if (page != nullptr) {
        const JsonNode* const meta = root->Get("meta");
        const JsonNode* const counts = meta != nullptr ? meta->Get("page") : nullptr;
        if (counts != nullptr) {
          page->totalPages = static_cast<int>(NumberOf(*counts, "totalPages", 0));
          page->totalRecords = static_cast<int>(NumberOf(*counts, "totalRecords", 0));
        }
      }
      return root;
    }

    /**
     * What means something in an RSQL filter, even in quotes.
     */
    constexpr std::string_view kRsqlSigns = "\"\\*;(),'";

    std::string Query(
      const std::vector<std::pair<std::string, std::string>>& parameters
    )
    {
      std::string out;
      for (const auto& [key, value] : parameters) {
        out += out.empty() ? "?" : "&";
        out += UrlEncode(key);
        if (!value.empty()) {
          out += "=" + UrlEncode(value);
        }
      }
      return out;
    }

    std::string Clauses(
      const std::vector<std::string>& clauses
    )
    {
      if (clauses.empty()) {
        return {};
      }
      if (clauses.size() == 1) {
        return clauses.front();
      }
      std::string out = "(";
      for (std::size_t i = 0; i < clauses.size(); ++i) {
        out += (i == 0 ? "" : ";") + clauses[i];
      }
      return out + ")";
    }
  } // namespace

  double IsoSeconds(
    const std::string& text
  )
  {
    // "YYYY-MM-DDTHH:MM:SS", each number read in turn after its separator; anything shorter is no time.
    int parts[6] = {};
    const char* at = text.data();
    const char* const end = text.data() + text.size();
    for (int i = 0; i < 6; ++i) {
      if (i > 0) {
        if (at == end || *at != "--T::"[i - 1]) {
          return 0;
        }
        ++at;
      }
      const auto read = std::from_chars(at, end, parts[i]);
      if (read.ec != std::errc{}) {
        return 0;
      }
      at = read.ptr;
    }
    const int year = parts[0];
    const int month = parts[1];
    const int day = parts[2];
    const int hour = parts[3];
    const int minute = parts[4];
    const int second = parts[5];
    if (month < 1 || month > 12 || day < 1 || day > 31) {
      return 0;
    }
    const std::chrono::sys_days date = std::chrono::year(year) / std::chrono::month(static_cast<unsigned>(month)) /
      std::chrono::day(static_cast<unsigned>(day));
    return static_cast<double>(date.time_since_epoch().count()) * 86400.0 + hour * 3600 + minute * 60 + second;
  }

  std::string RsqlSafe(
    const std::string& text
  )
  {
    std::string out;
    for (const char c : text) {
      if (!kRsqlSigns.contains(c)) {
        out += c;
      }
    }
    // Leading and trailing blanks: a search box's stray space would match nothing.
    const std::size_t first = out.find_first_not_of(' ');
    const std::size_t last = out.find_last_not_of(' ');
    return first == std::string::npos ? std::string() : out.substr(first, last - first + 1);
  }

  std::string IsoTime(
    const double seconds
  )
  {
    const auto whole = std::chrono::sys_seconds(std::chrono::seconds(static_cast<long long>(std::floor(seconds))));
    const auto day = std::chrono::floor<std::chrono::days>(whole);
    const std::chrono::year_month_day date(day);
    const std::chrono::hh_mm_ss time(whole - day);
    char text[32];
    std::snprintf(
      text,
      sizeof(text),
      "%04d-%02u-%02uT%02d:%02d:%02dZ",
      static_cast<int>(date.year()),
      static_cast<unsigned>(date.month()),
      static_cast<unsigned>(date.day()),
      static_cast<int>(time.hours().count()),
      static_cast<int>(time.minutes().count()),
      static_cast<int>(time.seconds().count())
    );
    return text;
  }

  const std::vector<std::string>& ReplaySorts()
  {
    static const std::vector<std::string> sorts{
      "-startTime",
      "startTime",
      "-replayTicks",
      "replayTicks",
      "-reviewsSummary.averageScore",
      "reviewsSummary.averageScore",
      "name",
      "-name",
      "-id",
      "id",
      "-endTime",
      "endTime",
      "validity",
      "-validity",
      "victoryCondition",
      "-victoryCondition",
    };
    return sorts;
  }

  bool IsRatingSort(
    const std::string& sort
  )
  {
    return sort == "-averageRating" || sort == "averageRating";
  }

  namespace
  {
    /**
     * A date bound as the API takes it: a bare YYYY-MM-DD widened to the day's start (or end); "" when it's neither.
     */
    std::string DateBound(
      const std::string& text,
      const bool endOfDay
    )
    {
      const std::string value = RsqlSafe(text);
      if (value.size() == 10 && IsoSeconds(value + "T00:00:00Z") > 0) {
        return value + (endOfDay ? "T23:59:59Z" : "T00:00:00Z");
      }
      return IsoSeconds(value) > 0 ? value : std::string();
    }

    /**
     * One of `allowed`, upper-cased; "" for anything else.
     */
    std::string OneOf(
      const std::string& text,
      const std::initializer_list<const char*> allowed
    )
    {
      std::string upper = text;
      for (char& c : upper) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      }
      for (const char* const name : allowed) {
        if (upper == name) {
          return upper;
        }
      }
      return {};
    }
  } // namespace

  std::string PlayerSearchUrl(
    const std::string& apiBase,
    const std::string& text,
    const int limit
  )
  {
    return apiBase + "/data/player" +
      Query({
        {"filter", "login==\"*" + RsqlSafe(text) + "*\""},
        {"fields[player]", "login"},
        {"sort", "login"},
        {"page[size]", std::to_string(std::clamp(limit, 1, 100))},
        {"page[totals]", ""},
      });
  }

  std::expected<std::vector<VaultPlayer>, std::string> ReadPlayerPage(
    const std::string& body,
    VaultPage* const page
  )
  {
    auto root = ReadRoot(body, page);
    if (!root) {
      return std::unexpected(root.error());
    }
    std::vector<VaultPlayer> players;
    for (const JsonNode& player : root->Get("data")->items) {
      VaultPlayer row{player.String("id"), Attributes(&player).String("login")};
      if (!row.id.empty() && row.id.find_first_not_of("0123456789") == std::string::npos) {
        players.push_back(std::move(row));
      }
    }
    return players;
  }

  std::string ReplaySearchUrl(
    const std::string& apiBase,
    const ReplayQuery& query
  )
  {
    std::vector<std::string> clauses;
    std::string ids;
    for (const std::string& id : query.playerIds) {
      if (!id.empty() && id.find_first_not_of("0123456789") == std::string::npos) {
        ids += (ids.empty() ? "" : ",") + ("\"" + id + "\"");
      }
    }
    if (!ids.empty()) {
      clauses.push_back("playerStats.player.id=in=(" + ids + ")");
    } else if (const std::string player = RsqlSafe(query.player); !player.empty()) {
      clauses.push_back("playerStats.player.login==\"" + player + "\"");
    }
    if (const std::string map = RsqlSafe(query.map); !map.empty()) {
      clauses.push_back("(mapVersion.map.displayName==\"*" + map + "*\",mapVersion.folderName==\"*" + map + "*\")");
    }
    if (const std::string author = RsqlSafe(query.mapAuthor); !author.empty()) {
      clauses.push_back("mapVersion.map.author.login==\"*" + author + "*\"");
    }
    if (const std::string title = RsqlSafe(query.title); !title.empty()) {
      clauses.push_back("name==\"*" + title + "*\"");
    }
    if (const std::string host = RsqlSafe(query.host); !host.empty()) {
      clauses.push_back("host.login==\"*" + host + "*\"");
    }
    const std::string id = RsqlSafe(query.id);
    const bool oneGame = !id.empty() && id.find_first_not_of("0123456789") == std::string::npos;
    if (oneGame) {
      clauses.push_back("id==\"" + id + "\"");
    }
    if (const std::string mod = RsqlSafe(query.featuredMod); !mod.empty()) {
      clauses.push_back("featuredMod.technicalName==\"" + mod + "\"");
    }
    if (const std::string board = RsqlSafe(query.leaderboard); !board.empty()) {
      clauses.push_back("playerStats.ratingChanges.leaderboard.technicalName==\"" + board + "\"");
    }
    if (
      const std::string faction = OneOf(query.faction, {"UEF", "AEON", "CYBRAN", "SERAPHIM", "NOMAD"}); !faction.empty()
    ) {
      clauses.push_back("playerStats.faction==\"" + faction + "\"");
    }
    if (
      const std::string victory =
        OneOf(query.victoryCondition, {"DEMORALIZATION", "DOMINATION", "ERADICATION", "SANDBOX"});
      !victory.empty()
    ) {
      clauses.push_back("victoryCondition==\"" + victory + "\"");
    }
    if (query.ratedOnly) {
      clauses.push_back("validity==\"VALID\"");
    }
    if (query.rankedMapOnly) {
      clauses.push_back("mapVersion.ranked==\"true\"");
    }
    constexpr int kRatingMeanOffset = 300; // displayed rating to the mean, as both FAF clients bridge it
    constexpr int kTicksPerMinute = 600;
    const auto bound = [&](
                         const char* const property,
                         const char* const op,
                         const std::optional<int>& value,
                         const int scale,
                         const int offset
                       ) {
      if (value) {
        clauses.push_back(std::string(property) + op + "\"" + std::to_string(*value * scale + offset) + "\"");
      }
    };
    bound("playerStats.ratingChanges.meanBefore", "=ge=", query.minRating, 1, kRatingMeanOffset);
    bound("playerStats.ratingChanges.meanBefore", "=le=", query.maxRating, 1, kRatingMeanOffset);
    bound("replayTicks", "=ge=", query.minMinutes, kTicksPerMinute, 0);
    bound("replayTicks", "=le=", query.maxMinutes, kTicksPerMinute, 0);
    bound("mapVersion.maxPlayers", "=ge=", query.mapMinPlayers, 1, 0);
    bound("mapVersion.maxPlayers", "=le=", query.mapMaxPlayers, 1, 0);
    if (query.minReviewScore && *query.minReviewScore > 0) {
      char score[16];
      std::snprintf(score, sizeof(score), "%.1f", std::clamp(*query.minReviewScore, 0.0, 5.0));
      clauses.push_back(std::string("reviewsSummary.averageScore=ge=\"") + score + "\"");
    }
    // One game by its id: a date would only hide what was asked for (an old game's id typed in).
    if (!oneGame) {
      if (const std::string after = DateBound(query.after, false); !after.empty()) {
        clauses.push_back("startTime=ge=\"" + after + "\"");
      }
      if (const std::string before = DateBound(query.before, true); !before.empty()) {
        clauses.push_back("startTime=le=\"" + before + "\"");
      }
    }
    const auto& sorts = ReplaySorts();
    const std::string sort =
      std::find(sorts.begin(), sorts.end(), query.sort) != sorts.end() ? query.sort : std::string("-startTime");
    std::vector<std::pair<std::string, std::string>> parameters{
      {"sort", sort},
      {"page[size]", std::to_string(std::clamp(query.pageSize, 1, 100))},
      {"page[number]", std::to_string(std::max(1, query.page))},
      {"include", "mapVersion,mapVersion.map,featuredMod,playerStats.player,playerStats.ratingChanges,reviewsSummary"},
    };
    if (query.totals) {
      parameters.insert(parameters.begin() + 3, {"page[totals]", ""});
    }
    if (!clauses.empty()) {
      parameters.emplace_back("filter", Clauses(clauses));
    }
    return apiBase + "/data/game" + Query(parameters);
  }

  std::expected<std::vector<VaultReplay>, std::string> ReadReplayPage(
    const std::string& body,
    VaultPage* const page
  )
  {
    auto root = ReadRoot(body, page);
    if (!root) {
      return std::unexpected(root.error());
    }
    const Included included = IndexIncluded(*root);
    std::vector<VaultReplay> rows;
    for (const JsonNode& game : root->Get("data")->items) {
      const JsonNode& attributes = Attributes(&game);
      VaultReplay row;
      row.id = game.String("id");
      row.title = attributes.String("name");
      row.startTime = attributes.String("startTime");
      row.endTime = attributes.String("endTime");
      if (const double start = IsoSeconds(row.startTime), end = IsoSeconds(row.endTime); start > 0 && end > start) {
        row.wallSeconds = end - start;
      }
      row.seconds = NumberOf(attributes, "replayTicks", 0) / 10.0;
      row.replayAvailable = attributes.Bool("replayAvailable");
      row.validity = attributes.String("validity");
      const JsonNode* const mod = One(game, "featuredMod", included);
      row.featuredMod = mod != nullptr ? Attributes(mod).String("technicalName") : std::string();
      if (row.featuredMod.empty()) {
        row.featuredMod = "faf";
      }
      if (const JsonNode* const version = One(game, "mapVersion", included)) {
        row.mapFolder = Attributes(version).String("folderName");
        const JsonNode* const map = One(*version, "map", included);
        row.mapName = map != nullptr ? Attributes(map).String("displayName") : std::string();
        if (row.mapName.empty()) {
          row.mapName = row.mapFolder;
        }
      } else if (row.featuredMod != "coop") {
        row.mapName = "Neroxis Map Generator";
      }
      if (const JsonNode* const reviews = One(game, "reviewsSummary", included)) {
        row.reviewScore = NumberOf(Attributes(reviews), "averageScore", 0);
        row.reviews = static_cast<int>(NumberOf(Attributes(reviews), "reviews", 0));
      }
      for (const JsonNode* const stat : Many(game, "playerStats", included)) {
        const JsonNode& stats = Attributes(stat);
        VaultReplayPlayer player;
        const JsonNode* const who = One(*stat, "player", included);
        player.login = who != nullptr ? Attributes(who).String("login") : std::string();
        player.team = HasNumber(stats, "team") ? static_cast<int>(NumberOf(stats, "team", -1)) : -1;
        player.faction = stats.String("faction");
        player.result = stats.String("result");
        player.score = NumberOf(stats, "score", 0);
        // The leaderboard's journal first, else the stat's own numbers from before the game.
        double mean = 0;
        double deviation = 0;
        bool known = false;
        for (const JsonNode* const change : Many(*stat, "ratingChanges", included)) {
          const JsonNode& journal = Attributes(change);
          if (HasNumber(journal, "meanBefore")) {
            mean = NumberOf(journal, "meanBefore", 0);
            deviation = NumberOf(journal, "deviationBefore", 0);
            known = true;
            if (HasNumber(journal, "meanAfter")) {
              player.ratingAfter = static_cast<int>(
                std::trunc(NumberOf(journal, "meanAfter", 0) - 3.0 * NumberOf(journal, "deviationAfter", 0))
              );
              player.changed = true;
            }
            break;
          }
        }
        if (!known && HasNumber(stats, "beforeMean")) {
          mean = NumberOf(stats, "beforeMean", 0);
          deviation = NumberOf(stats, "beforeDeviation", 0);
          known = true;
        }
        player.rated = known;
        player.rating = known ? static_cast<int>(std::trunc(mean - 3.0 * deviation)) : 0;
        row.players.push_back(std::move(player));
      }
      rows.push_back(std::move(row));
    }
    return rows;
  }

  std::optional<int> AverageRating(
    const VaultReplay& replay
  )
  {
    double total = 0;
    int count = 0;
    for (const VaultReplayPlayer& player : replay.players) {
      if (player.rated) {
        total += player.rating;
        ++count;
      }
    }
    return count > 0 ? std::optional<int>(static_cast<int>(std::floor(total / count + 0.5))) : std::nullopt;
  }

  void AddReplayPage(
    std::vector<VaultReplay>& rows,
    std::vector<VaultReplay> page
  )
  {
    std::set<std::string> known;
    for (const VaultReplay& row : rows) {
      known.insert(row.id);
    }
    for (VaultReplay& row : page) {
      if (known.insert(row.id).second) {
        rows.push_back(std::move(row));
      }
    }
  }

  void SortByAverageRating(
    std::vector<VaultReplay>& rows,
    const bool highestFirst
  )
  {
    std::ranges::stable_sort(rows, [highestFirst](const VaultReplay& left, const VaultReplay& right) {
      const std::optional<int> a = AverageRating(left);
      const std::optional<int> b = AverageRating(right);
      if (!a || !b) {
        return a.has_value() && !b.has_value();
      }
      return highestFirst ? *a > *b : *a < *b;
    });
  }

  std::string ReplayDownloadUrl(
    const std::string& replayBase,
    const std::string& id
  )
  {
    std::string digits;
    for (const char c : id) {
      if (c >= '0' && c <= '9') {
        digits += c;
      }
    }
    return replayBase + "/" + digits;
  }

  std::string ReplayFileUrl(
    const std::string& contentBase,
    const std::string& id
  )
  {
    std::uint64_t game = 0;
    const auto [end, error] = std::from_chars(id.data(), id.data() + id.size(), game);
    if (error != std::errc{} || end != id.data() + id.size()) {
      return {};
    }
    std::string url = contentBase + "/replays/";
    for (const std::uint64_t part : {100'000'000u, 1'000'000u, 10'000u, 100u}) {
      url += std::to_string(game / part % 100) + "/";
    }
    return url + std::to_string(game) + ".fafreplay";
  }

  std::string MapContentUrl(
    const std::string& contentBase,
    const std::string& folder,
    const std::string& subfolder,
    const std::string& extension
  )
  {
    std::string name;
    for (const char c : folder) {
      name += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }
    if (name.empty() || name.size() > 200 || name.rfind("neroxis_map_generator", 0) == 0) {
      return {};
    }
    std::string url = contentBase + "/maps/" + subfolder;
    for (const unsigned char c : name) {
      if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-') {
        url += static_cast<char>(c);
      } else {
        char escaped[4];
        (void)std::snprintf(escaped, sizeof(escaped), "%%%02X", static_cast<unsigned>(c));
        url += escaped;
      }
    }
    return url + extension;
  }

  std::string ApiUrl(
    const std::string& apiBase,
    const std::string& path,
    const std::vector<std::pair<std::string, std::string>>& parameters
  )
  {
    return apiBase + path + Query(parameters);
  }

  std::string ModSearchUrl(
    const std::string& apiBase,
    const ModQuery& query
  )
  {
    std::vector<std::string> clauses{"latestVersion.hidden==\"false\""};
    const auto has = [](const std::string& field, const std::string& text) {
      return field + "==\"*" + text + "*\"";
    };
    // A character that RSQL has a use for parts a word: "Ann's" finds the mod as "Ann" and "s", but not as "Anns".
    std::string name = query.name;
    std::ranges::replace_if(name, [](const char c) {
      return kRsqlSigns.contains(c);
    }, ' ');
    std::istringstream words(name);
    for (std::string word; words >> word;) {
      clauses.push_back(
        "(" + has("displayName", word) + "," + has("author", word) + "," + has("uploader.login", word) + ")"
      );
    }
    if (const std::string author = RsqlSafe(query.author); !author.empty()) {
      clauses.push_back("(" + has("author", author) + "," + has("uploader.login", author) + ")");
    }
    if (query.type == "UI" || query.type == "SIM") {
      clauses.push_back("latestVersion.type==\"" + query.type + "\"");
    }
    if (query.recommendedOnly) {
      clauses.push_back("recommended==\"true\"");
    }
    std::string sort = query.sort;
    if (
      sort != "-reviewsSummary.lowerBound" && sort != "-latestVersion.createTime" &&
      sort != "-latestVersion.updateTime" && sort != "displayName"
    ) {
      sort = "-reviewsSummary.lowerBound";
    }
    return apiBase + "/data/mod" +
      Query({
        {"filter", Clauses(clauses)},
        {"sort", sort},
        {"page[size]", std::to_string(std::clamp(query.pageSize, 1, 100))},
        {"page[number]", std::to_string(std::max(1, query.page))},
        {"page[totals]", ""},
        {"include", "latestVersion,latestVersion.reviewsSummary,reviewsSummary,uploader"},
      });
  }

  std::expected<std::vector<VaultMod>, std::string> ReadModPage(
    const std::string& body,
    VaultPage* const page
  )
  {
    auto root = ReadRoot(body, page);
    if (!root) {
      return std::unexpected(root.error());
    }
    const Included included = IndexIncluded(*root);
    std::vector<VaultMod> rows;
    for (const JsonNode& mod : root->Get("data")->items) {
      const JsonNode& attributes = Attributes(&mod);
      VaultMod row;
      row.id = mod.String("id");
      row.name = attributes.String("displayName");
      row.author = attributes.String("author");
      row.recommended = attributes.Bool("recommended");
      if (const JsonNode* const uploader = One(mod, "uploader", included)) {
        row.uploader = Attributes(uploader).String("login");
      }
      const JsonNode* const latest = One(mod, "latestVersion", included);
      const JsonNode& version = Attributes(latest);
      row.uid = version.String("uid");
      row.version = version.String("version");
      row.description = version.String("description");
      row.type = version.String("type");
      row.ranked = version.Bool("ranked");
      row.downloadUrl = version.String("downloadUrl");
      row.thumbnailUrl = version.String("thumbnailUrl");
      row.updateTime = version.String("updateTime");
      const JsonNode* reviews = One(mod, "reviewsSummary", included);
      if (reviews == nullptr && latest != nullptr) {
        reviews = One(*latest, "reviewsSummary", included);
      }
      if (reviews != nullptr) {
        row.reviewScore = NumberOf(Attributes(reviews), "averageScore", 0);
        row.reviews = static_cast<int>(NumberOf(Attributes(reviews), "reviews", 0));
      }
      rows.push_back(std::move(row));
    }
    return rows;
  }

  std::expected<ModUpdate, std::string> PlanModUpdate(
    const std::string& body,
    const std::string& uid,
    const int localVersion
  )
  {
    const auto root = ReadRoot(body, nullptr);
    if (!root) {
      return std::unexpected(root.error());
    }
    const auto& versions = root->Get("data")->items;
    if (uid.empty() || versions.size() != 1 || Attributes(&versions.front()).String("uid") != uid) {
      return std::unexpected("No published mod matches this UID. Use Upload for a first release.");
    }
    const auto& source = versions.front();
    auto included = IndexIncluded(*root);
    // JSON:API can omit the latest version from included when it's the primary resource.
    included[source.String("type") + "/" + source.String("id")] = &source;
    const auto* mod = One(source, "mod", included);
    if (!mod) {
      return std::unexpected("FAF did not identify the original mod.");
    }
    ModUpdate update;
    update.name = Attributes(mod).String("displayName");
    update.uploader = Attributes(One(*mod, "uploader", included)).String("login");
    const auto& latest = Attributes(One(*mod, "latestVersion", included));
    const std::string number = latest.String("version");
    const auto parsed = std::from_chars(number.data(), number.data() + number.size(), update.published);
    if (
      update.name.empty() || update.uploader.empty() || parsed.ec != std::errc{} ||
      parsed.ptr != number.data() + number.size() || update.published < 0 || update.published >= 32767 ||
      localVersion < 0 || localVersion > 32767
    ) {
      return std::unexpected("Cannot verify the published name, uploader or version.");
    }
    // Keep an author's already advanced version, including skipped development revisions.
    update.version = std::max(localVersion, update.published + 1);
    std::random_device random;
    update.uid = "xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
    for (char& c : update.uid) {
      if (c == 'x' || c == 'y') {
        c = "0123456789abcdef"[c == 'y' ? 8 + (random() & 3U) : random() & 15U];
      }
    }
    return update;
  }

  std::expected<std::string, std::string> UpdatedModInfo(
    const std::string& text,
    const std::string& oldUid,
    const int localVersion,
    const ModUpdate& update
  )
  {
    if (
      update.name.empty() || update.name.find_first_of("\r\n") != std::string::npos || update.uid.size() != 36 ||
      update.uid.find_first_not_of("0123456789abcdef-") != std::string::npos || oldUid.empty() ||
      oldUid == update.uid || update.version < localVersion || update.version < 1 || update.version > 32767
    ) {
      return std::unexpected("Invalid new mod metadata.");
    }
    std::string name = "\"";
    for (const char c : update.name) {
      if (c == '"' || c == '\\') {
        name += '\\';
      }
      name += c;
    }
    std::map<std::string, std::string> replacements = {
      {"name", name + "\""}, {"uid", "\"" + update.uid + "\""}, {"version", std::to_string(update.version)}
    };
    // Only replace simple, standalone assignments. Never run mod code or match lines inside descriptions or tables.
    std::string out;
    std::size_t copied = 0;
    int depth = 0;
    std::string close;
    for (std::size_t pos = text.starts_with("\xef\xbb\xbf") ? 3 : 0; pos < text.size();) {
      auto end = text.find('\n', pos);
      if (end == std::string::npos)
        end = text.size();
      const std::string_view line(text.data() + pos, end - pos);
      std::size_t i = 0;
      if (depth == 0 && close.empty()) {
        const auto first = line.find_first_not_of(" \t");
        if (first != std::string_view::npos) {
          const auto last = line.find_first_of(" \t=", first);
          const std::string key(line.substr(first, last - first));
          if (key == "name" || key == "uid" || key == "version") {
            const auto equals = line.find_first_not_of(" \t", last);
            const auto start =
              equals == line.npos || line[equals] != '=' ? line.npos : line.find_first_not_of(" \t", equals + 1);
            if (start == line.npos || !replacements.contains(key)) {
              return std::unexpected("Missing or repeated " + key + " in mod_info.lua.");
            }
            const char quote = line[start];
            const bool quoted = quote == '\'' || quote == '"';
            const auto from = start + (quoted ? 1 : 0);
            auto to = quoted ? line.find(quote, from) : line.find_first_not_of("0123456789", from);
            if (!quoted && to == line.npos)
              to = line.size();
            if (to == line.npos || to == from || (!quoted && key != "version")) {
              return std::unexpected("Expected a simple " + key + " value in mod_info.lua.");
            }
            const auto value = line.substr(from, to - from);
            const auto after = to + (quoted ? 1 : 0);
            const auto tail = line.find_first_not_of(" \t;\r", after);
            if (
              (tail != line.npos && !line.substr(tail).starts_with("--")) || (key == "uid" && value != oldUid) ||
              (key == "version" && value != std::to_string(localVersion))
            ) {
              return std::unexpected("Check " + key + " in mod_info.lua and reopen the upload dialog.");
            }
            out.append(text, copied, pos + start - copied);
            out += replacements.at(key);
            replacements.erase(key);
            copied = pos + after;
            i = after;
          }
        }
      }
      while (i < line.size()) {
        if (!close.empty()) {
          const auto at = line.find(close, i);
          if (at == line.npos)
            break;
          i = at + close.size();
          close.clear();
        } else if (line[i] == '"' || line[i] == '\'') {
          const char quote = line[i++];
          while (i < line.size() && line[i] != quote)
            i += line[i] == '\\' ? 2 : 1;
          ++i;
        } else {
          const bool comment = line.substr(i).starts_with("--");
          if (comment)
            i += 2;
          if (i < line.size() && line[i] == '[') {
            const auto at = line.find_first_not_of('=', i + 1);
            if (at != line.npos && line[at] == '[') {
              close = "]" + std::string(at - i - 1, '=') + "]";
              i = at + 1;
              continue;
            }
          }
          if (comment)
            break;
          depth += line[i] == '{' ? 1 : line[i] == '}' ? -1 : 0;
          ++i;
        }
      }
      pos = end + 1;
    }
    if (!replacements.empty() || !close.empty() || depth != 0) {
      return std::unexpected("Check name, uid and version in mod_info.lua. Use one assignment per line.");
    }
    out.append(text, copied);
    return out;
  }
} // namespace scfa::online
