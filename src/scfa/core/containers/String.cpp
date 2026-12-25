// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "String.h"

#include <utility>
#include <cstdarg>
#include <cstring>
#include <string_view>

#if SCFA_PLATFORM_WINDOWS
#include <Windows.h>
#endif
using namespace scfa;

fa::string scfa::sWhitespaceChars{" \n\t\r"};

/**
 * Advances `pos` UTF-8 codepoints (or to end-of-string) and returns the
 * resulting byte offset from the original string start.
 */
int scfa::STR_Utf8ByteOffset(
  const StrArg str,
  const int pos
)
{
  const char* itr = str;
  int i;
  for (i = 0; *itr; ++i) {
    if (i >= pos) {
      break;
    }
    itr = STR_NextUtf8Char(itr);
  }
  return itr - str;
}

/**
 * Counts UTF-8 codepoints in `str` by walking codepoint boundaries via
 * `STR_NextUtf8Char` until the terminating NUL.
 */
int scfa::STR_Utf8Len(
  char const* str
)
{
  int i;
  for (i = 0; *str; ++i) {
    str = STR_NextUtf8Char(str);
  }
  return i;
}

/**
 * Advances to the next UTF-8 codepoint boundary, stopping at NUL.
 */
const char* scfa::STR_NextUtf8Char(
  const char* str
)
{
  if (*str) {
    char c;
    do {
      c = *++str;
    } while (c && (c & 0xC0) == 0x80);
  }
  return str;
}

/**
 * Walks backward to the previous UTF-8 codepoint boundary, bounded by
 * `start` when non-null.
 */
const char* scfa::STR_PreviousUtf8Char(
  const char* str,
  const char* start
)
{
  char c;
  do {
    if (start != nullptr && str <= start) {
      break;
    }
    c = *--str;
  } while ((c & 0xC0) == 0x80);
  return str;
}

/**
 * Walks UTF-8 codepoint boundaries to extract one `[pos, pos+len)` codepoint
 * range; throws `std::out_of_range` when `pos` is past end-of-string.
 */
fa::string scfa::STR_Utf8SubString(
  StrArg str,
  const int pos,
  const int len
)
{
  const char* start = nullptr;
  for (int i = 0;; ++i) {
    if (i == pos) {
      start = str;
    }
    if (i == pos + len) {
      if (str != nullptr) {
        return fa::string{start, static_cast<std::size_t>(str - start)};
      }
      break;
    }
    if (!*str) {
      break;
    }
    str = STR_NextUtf8Char(str);
  }
  if (start == nullptr) {
    throw std::out_of_range{fa::string{"index over the string end"}.to_std()};
  }
  return fa::string{start, static_cast<std::size_t>(str - start)};
}

/**
 * Encodes one wide character to UTF-8 (1-3 bytes) when `limit` permits and
 * returns the next write position; otherwise returns the original `dest`.
 */
char* scfa::STR_EncodeUtf8Char(
  char* dest,
  const wchar_t chr,
  const char* limit
)
{
  if (chr >= 0x80) {
    if (chr >= 0x800) {
      if (!limit || dest + 3 <= limit) {
        dest[0] = (chr >> 12) | 0xE0;
        dest[1] = ((chr >> 6) & 0x3F) | 0x80;
        dest[2] = (chr & 0x3F) | 0x80;
        return dest + 3;
      }
    } else if (!limit || dest + 2 <= limit) {
      dest[0] = (chr >> 6) | 0xC0;
      dest[1] = (chr & 0x3F) | 0x80;
      return dest + 2;
    }
  } else if (!limit || dest + 1 <= limit) {
    dest[0] = chr;
    return dest + 1;
  }
  return dest;
}

/**
 * Decodes one UTF-8 sequence and returns the pointer advanced past consumed
 * bytes, preserving binary continuation-byte validation behavior.
 */
const char* scfa::STR_DecodeUtf8Char(
  const char* str,
  wchar_t& dest
)
{
  const char* cursor = str + 1;
  const signed char leadSigned = static_cast<signed char>(*str);
  const unsigned char lead = static_cast<unsigned char>(*str);

  wchar_t codepoint = static_cast<wchar_t>(leadSigned);
  if ((lead & 0x80u) != 0u) {
    if ((lead & 0xE0u) == 0xC0u) {
      codepoint = static_cast<wchar_t>((lead & 0x1Fu) << 6);
    } else {
      if ((lead & 0xF0u) == 0xE0u) {
        codepoint = static_cast<wchar_t>((lead & 0x0Fu) << 12);
      } else {
        if ((lead & 0xF8u) != 0xF0u) {
          dest = codepoint;
          return cursor;
        }

        codepoint = 0;
        const unsigned char c2 = static_cast<unsigned char>(*cursor);
        if ((c2 & 0xC0u) != 0x80u) {
          dest = codepoint;
          return cursor;
        }

        codepoint = static_cast<wchar_t>((c2 & 0x3Fu) << 12);
        cursor = str + 2;
      }

      const unsigned char c3 = static_cast<unsigned char>(*cursor);
      if ((c3 & 0xC0u) != 0x80u) {
        dest = codepoint;
        return cursor;
      }

      codepoint = static_cast<wchar_t>(codepoint | ((c3 & 0x3Fu) << 6));
      ++cursor;
    }

    const unsigned char c4 = static_cast<unsigned char>(*cursor);
    if ((c4 & 0xC0u) == 0x80u) {
      codepoint = static_cast<wchar_t>(codepoint | (c4 & 0x3Fu));
      ++cursor;
    }
  }

  dest = codepoint;
  return cursor;
}

/**
 * Encodes one wide-character string as UTF-8 via `STR_EncodeUtf8Char`,
 * appending each codepoint until the terminating NUL.
 */
fa::string scfa::STR_WideToUtf8(
  const wchar_t* str
)
{
  fa::string builder{};
  if (str != nullptr) {
    char buff[4];
    for (wchar_t c = *str; c; c = *++str) {
      const char* end = STR_EncodeUtf8Char(buff, c, &buff[sizeof(buff)]);
      builder.append(buff, end - buff);
    }
  }
  return builder;
}

/**
 * Decodes a UTF-8 byte string into a wide-character string via `STR_DecodeUtf8Char`, appending each codepoint until the
 * terminating NUL.
 */
std::wstring scfa::STR_Utf8ToWide(
  StrArg str
)
{
  std::wstring builder{};
  if (str == nullptr) {
    return builder;
  }
  wchar_t c;
  for (str = STR_DecodeUtf8Char(str, c); c; str = STR_DecodeUtf8Char(str, c)) {
    builder.append(1, c);
  }
  return builder;
}

#if SCFA_PLATFORM_WINDOWS
std::wstring scfa::STR_PathTextToWide(
  StrArg str
)
{
  if (str == nullptr || *str == '\0') {
    return {};
  }
  const int bytes = static_cast<int>(std::strlen(str));
  UINT codePage = CP_UTF8;
  DWORD flags = MB_ERR_INVALID_CHARS;
  int count = ::MultiByteToWideChar(codePage, flags, str, bytes, nullptr, 0);
  if (count <= 0) {
    codePage = CP_ACP;
    flags = 0;
    count = ::MultiByteToWideChar(codePage, flags, str, bytes, nullptr, 0);
  }
  std::wstring wide(static_cast<std::size_t>(count > 0 ? count : 0), L'\0');
  if (count > 0) {
    (void)::MultiByteToWideChar(codePage, flags, str, bytes, wide.data(), count);
  }
  return wide;
}
#endif

/**
 * Skips delimiter characters, strongly assigns the next token to `dest`, and
 * advances the scan pointer past one trailing delimiter.
 */
bool scfa::STR_GetToken(
  StrArg& find,
  const char* str,
  fa::string& dest
)
{
  int c = *find;
  while (c && strchr(str, c) != nullptr) {
    c = *++find;
  }
  if (c) {
    // Run to the end of the token: advance while the character is NOT a
    // delimiter, and stop on the first one that is.
    const char* start = find;
    c = *++find;
    while (c && strchr(str, c) == nullptr) {
      c = *++find;
    }
    dest.assign_owned_strong(std::string_view(start, static_cast<std::size_t>(find - start)));
    if (c) {
      ++find;
    }
    return true;
  }
  dest.clear();
  find = nullptr;
  return false;
}

/**
 * Reads tokens from one mutable scan pointer and appends each token to the
 * output vector.
 */
void scfa::STR_GetTokens(
  StrArg find,
  const char* str,
  fa::vector<fa::string>& vec
)
{
  fa::string token{};
  const char* const delimiters = str;
  if (STR_GetToken(find, delimiters, token)) {
    do {
      vec.push_back(token);
    } while (STR_GetToken(find, delimiters, token));
  }
}

/**
 * Walks backward across UTF-8 codepoint boundaries from `pos` and returns the
 * start index of the current/previous word boundary.
 */
int scfa::STR_GetWordStartIndex(
  fa::string& str,
  const int pos
)
{
  if (STR_Utf8Len(str.data()) <= 1) {
    return 0;
  }

  const char* const begin = str.data();
  const char* cursor = begin + STR_Utf8ByteOffset(begin, pos);
  int index = pos;
  bool boundary = false;

  while (cursor > begin) {
    cursor = STR_PreviousUtf8Char(cursor, begin);
    const char c = *cursor;
    const auto whitespacePos = sWhitespaceChars.find(&c, 0, 1);

    if (boundary) {
      if (whitespacePos != fa::string::npos) {
        return index;
      }
    } else {
      boundary = whitespacePos == fa::string::npos;
    }

    --index;
  }

  return index;
}

/**
 * Scans forward from `pos` and returns the first non-whitespace codepoint
 * after the next whitespace separator; returns UTF-8 length when none exists.
 */
int scfa::STR_GetNextWordStartIndex(
  fa::string& str,
  int pos
)
{
  const char* const begin = str.data();
  const int len = STR_Utf8Len(begin);
  if (len == 0 || pos >= len) {
    return len;
  }

  const char* cursor = begin + STR_Utf8ByteOffset(begin, pos);
  int index = pos;
  bool seenWhitespace = false;

  while (*cursor != '\0') {
    const char c = *cursor;
    const bool isWhitespace = (sWhitespaceChars.find(&c, 0, 1) != fa::string::npos);

    if (seenWhitespace) {
      if (!isWhitespace) {
        return index;
      }
    } else {
      seenWhitespace = isWhitespace;
    }

    ++index;
    cursor = STR_NextUtf8Char(cursor);
  }

  return index;
}

/**
 * Returns whether `str` has suffix `end`, requiring `str` to be strictly
 * longer than `end`.
 */
bool scfa::STR_EndsWith(
  const StrArg str,
  const StrArg end
)
{
  const unsigned int strLen = strlen(str);
  const unsigned int endLen = strlen(end);
  return strLen > endLen && !strcmp(&str[strLen - endLen], end);
}

/**
 * Returns whether `str` begins with `start`.
 */
bool scfa::STR_StartsWith(
  const StrArg str,
  const StrArg start
)
{
  return strncmp(str, start, strlen(start)) == 0;
}

/**
 * Returns whether `str` ends with `end` using ASCII case-insensitive
 * comparison.
 */
bool scfa::STR_EndsWithNoCase(
  const StrArg str,
  const StrArg end
)
{
  const unsigned int strLen = strlen(str);
  const unsigned int endLen = strlen(end);
  return strLen > endLen && !_stricmp(&str[strLen - endLen], end);
}

/**
 * Returns whether `str` begins with `start` using ASCII case-insensitive
 * comparison.
 */
bool scfa::STR_StartsWithNoCase(
  const StrArg str,
  const StrArg start
)
{
  return _strnicmp(str, start, strlen(start)) == 0;
}

bool scfa::STR_EqualsNoCaseN(
  const StrArg lhs,
  const StrArg rhs,
  const std::size_t count
)
{
  if (count == 0u) {
    return true;
  }
  if (lhs == nullptr || rhs == nullptr) {
    return false;
  }

  for (std::size_t i = 0; i < count; ++i) {
    unsigned char a = static_cast<unsigned char>(lhs[i]);
    unsigned char b = static_cast<unsigned char>(rhs[i]);
    if (a == '\0' || b == '\0') {
      return a == b;
    }

    if (a >= 'A' && a <= 'Z') {
      a = static_cast<unsigned char>(a + ('a' - 'A'));
    }
    if (b >= 'A' && b <= 'Z') {
      b = static_cast<unsigned char>(b + ('a' - 'A'));
    }
    if (a != b) {
      return false;
    }
  }

  return true;
}

int scfa::STR_CompareNoCase(
  const StrArg lhs,
  const StrArg rhs
)
{
  if (lhs == rhs) {
    return 0;
  }
  if (lhs == nullptr) {
    return -1;
  }
  if (rhs == nullptr) {
    return 1;
  }
  return _stricmp(lhs, rhs);
}

bool scfa::STR_FileNameOrderLess(
  const StrArg lhs,
  const StrArg rhs
) noexcept
{
  const auto upper = [](const char c) noexcept {
    const auto byte = static_cast<unsigned char>(c);
    return byte >= 'a' && byte <= 'z' ? static_cast<unsigned char>(byte - ('a' - 'A')) : byte;
  };
  std::size_t at = 0;
  for (; upper(lhs[at]) == upper(rhs[at]); ++at) {
    if (lhs[at] == '\0') {
      return std::strcmp(lhs, rhs) < 0; // equal apart from case: byte order
    }
  }
  return upper(lhs[at]) < upper(rhs[at]);
}

bool scfa::STR_ContainsNoCase(
  const StrArg str,
  const StrArg needle
)
{
  if (needle == nullptr || needle[0] == '\0') {
    return true;
  }
  if (str == nullptr) {
    return false;
  }

  const fa::string haystackLower = STR_ToLower(str);
  const fa::string needleLower = STR_ToLower(needle);
  return haystackLower.contains(std::string_view(needleLower.data(), needleLower.size()));
}

bool scfa::STR_EqualsNoCase(
  const StrArg lhs,
  const StrArg rhs
)
{
  if (lhs == nullptr || rhs == nullptr) {
    return lhs == rhs;
  }
  return _stricmp(lhs, rhs) == 0;
}

/**
 * Validates one identifier token using ASCII `[A-Za-z_]` start and
 * `[A-Za-z0-9_]*` tail rules.
 */
bool scfa::STR_IsIdent(
  StrArg str
)
{
  char c = *str++;
  if (c == '\0' || ((c < 'A' || c > 'Z') && (c < 'a' || c > 'z') && c != '_')) {
    return false;
  }
  c = *str++;
  while (c) {
    if ((c < 'A' || c > 'Z') && (c < 'a' || c > 'z') && (c < '0' || c > '9') && c != '_') {
      return false;
    }
    c = *str++;
  }
  return true;
}

/**
 * Replaces every occurrence of `what` in `str` with `with` while `unk` is
 * non-zero, returning the number of replacements performed.
 */
int scfa::STR_Replace(
  fa::string& str,
  const StrArg what,
  const StrArg with,
  const unsigned int unk
)
{
  const std::size_t whatLength = std::strlen(what);
  const std::size_t withLength = std::strlen(with);

  int replaceCount = 0;
  if (unk != 0u) {
    std::size_t searchPos = 0u;
    while ((searchPos = str.find(what, searchPos, whatLength)) != fa::string::npos) {
      str.replace(searchPos, whatLength, std::string_view{with, withLength});
      searchPos += withLength;
      ++replaceCount;
    }
  }
  return replaceCount;
}

int scfa::STR_ParseUInt32(
  const StrArg str
)
{
  if (str == nullptr) {
    return 0;
  }
  if (_strnicmp(str, "0x", 2) == 0) {
    return STR_Xtoi(&str[2]);
  }
  return atoi(str);
}

int scfa::STR_Xtoi(
  StrArg str
)
{
  int res = 0;
  if (str != nullptr) {
    // Spelling them as the signed `c - '0' <= 9` accepted every byte below '0'
    // too and folded its negative value into the result instead of stopping at
    // the first non-digit.
    for (char c = *str; c != '\0'; c = *++str) {
      res *= 16;
      if (c >= '0' && c <= '9') {
        res += c - '0';
      } else if (c >= 'A' && c <= 'F') {
        res += 10 + c - 'A';
      } else if (c >= 'a' && c <= 'f') {
        res += 10 + c - 'a';
      } else {
        return res;
      }
    }
  }
  return res;
}

bool scfa::STR_IsAsciiWhitespace(
  const char ch
)
{
  switch (ch) {
  case ' ':
  case '\t':
  case '\n':
  case '\r':
  case '\f':
  case '\v':
    return true;
  default:
    return false;
  }
}

namespace
{
  enum class WildcardMatchStepResult : int
  {
    Mismatch = 0,
    Match = 1,
    Star = 2,
    PrefixExhausted = 3,
    PatternExhausted = 4
  };

  char FoldWildcardChar(
    const char c,
    const bool caseSensitive
  )
  {
    if (caseSensitive) {
      return c;
    }
    if (c >= 'A' && c <= 'Z') {
      return static_cast<char>(c + ('a' - 'A'));
    }
    return c;
  }

  /**
   * Advances one wildcard match lane across literal/`?`/`*` tokens and reports
   * the state-machine transition result.
   */
  [[nodiscard]] WildcardMatchStepResult AdvanceWildcardLiteralLane(
    const char*& text,
    const char*& pattern
  ) noexcept
  {
    const char* textCursor = text;
    const char* patternCursor = pattern;
    char patternChar = *patternCursor;
    if (patternChar == '\0') {
      return (*textCursor != '\0') ? WildcardMatchStepResult::PatternExhausted : WildcardMatchStepResult::Match;
    }

    while (true) {
      ++patternCursor;
      if (patternChar == '?') {
        const char textChar = *textCursor++;
        if (textChar == '\0') {
          return WildcardMatchStepResult::PrefixExhausted;
        }

        if (static_cast<signed char>(textChar) < 0 && ((*textCursor & 0xC0) == 0x80)) {
          char continuationByte = 0;
          do {
            continuationByte = *++textCursor;
          } while ((continuationByte & 0xC0) == 0x80);
        }
      } else if (patternChar == '*') {
        text = textCursor;
        pattern = patternCursor;
        return WildcardMatchStepResult::Star;
      } else {
        const char textChar = *textCursor++;
        if (textChar != patternChar) {
          return (textChar != '\0') ? WildcardMatchStepResult::Mismatch : WildcardMatchStepResult::PrefixExhausted;
        }
      }

      patternChar = *patternCursor;
      if (patternChar == '\0') {
        return (*textCursor != '\0') ? WildcardMatchStepResult::PatternExhausted : WildcardMatchStepResult::Match;
      }
    }
  }

  [[nodiscard]] int MatchWildcardPatternLane(
    const char* text,
    const char* pattern
  ) noexcept
  {
    WildcardMatchStepResult result = AdvanceWildcardLiteralLane(text, pattern);
    if (result != WildcardMatchStepResult::Star) {
      return std::to_underlying(result);
    }

    while (true) {
      for (;; ++text) {
        const char patternChar = *pattern;
        if (patternChar != '*' && patternChar != '?') {
          // Skip to the next character equal to the pattern's. The text's end is tested before
          // each step, so when the pattern is used up (a star ended it) the scan stops on the
          // terminator and the star takes the rest of the text (issue #530).
          char scanChar = *text;
          while (scanChar != patternChar) {
            if (scanChar == '\0') {
              return std::to_underlying(WildcardMatchStepResult::PrefixExhausted);
            }
            scanChar = *++text;
          }
        }

        result = AdvanceWildcardLiteralLane(text, pattern);
        if (result != WildcardMatchStepResult::Mismatch) {
          if (result == WildcardMatchStepResult::Star) {
            break;
          }
          if (result != WildcardMatchStepResult::PatternExhausted) {
            return std::to_underlying(result);
          }
        }
      }
    }
  }
} // namespace

/**
 * Calls the wildcard matcher in default case-sensitive mode.
 */
bool scfa::STR_MatchWildcard(
  StrArg text,
  StrArg pattern
)
{
  return STR_MatchWildcard(text, pattern, true);
}

bool scfa::STR_MatchWildcard(
  StrArg text,
  StrArg pattern,
  const bool caseSensitive
)
{
  if (text == nullptr || pattern == nullptr) {
    return false;
  }

  if (caseSensitive) {
    return MatchWildcardPatternLane(text, pattern) == std::to_underlying(WildcardMatchStepResult::Match);
  }

  const char* starPattern = nullptr;
  const char* starText = nullptr;

  while (*text != '\0') {
    if (*pattern == '*') {
      starPattern = pattern++;
      starText = text;
      continue;
    }

    const bool charsMatch =
      (*pattern == '?') || (FoldWildcardChar(*pattern, caseSensitive) == FoldWildcardChar(*text, caseSensitive));
    if (charsMatch) {
      ++pattern;
      ++text;
      continue;
    }

    if (starPattern == nullptr) {
      return false;
    }

    pattern = starPattern + 1;
    text = ++starText;
  }

  while (*pattern == '*') {
    ++pattern;
  }

  return *pattern == '\0';
}

/**
 * Calls wildcard-prefix validation in default case-sensitive mode.
 */
bool scfa::STR_WildcardValidPrefix(
  StrArg prefix,
  StrArg pattern
)
{
  return STR_WildcardValidPrefix(prefix, pattern, true);
}

bool scfa::STR_WildcardValidPrefix(
  StrArg prefix,
  StrArg pattern,
  const bool caseSensitive
)
{
  if (prefix == nullptr || pattern == nullptr) {
    return false;
  }

  if (caseSensitive) {
    const int result = MatchWildcardPatternLane(prefix, pattern);
    return result == std::to_underlying(WildcardMatchStepResult::Match) ||
      result == std::to_underlying(WildcardMatchStepResult::PrefixExhausted);
  }

  const char* starPattern = nullptr;
  const char* starPrefix = nullptr;

  while (*prefix != '\0') {
    if (*pattern == '*') {
      starPattern = pattern++;
      starPrefix = prefix;
      continue;
    }

    const bool charsMatch =
      (*pattern == '?') || (FoldWildcardChar(*pattern, caseSensitive) == FoldWildcardChar(*prefix, caseSensitive));
    if (charsMatch) {
      ++pattern;
      ++prefix;
      continue;
    }

    if (starPattern == nullptr) {
      return false;
    }

    pattern = starPattern + 1;
    prefix = ++starPrefix;
  }

  return true;
}

fa::string scfa::STR_GetWhitespaceCharacters()
{
  return fa::string{sWhitespaceChars};
}

/**
 * Returns `str` without its trailing `chr` delimiter (or without the last
 * character when `chr==0`).
 */
fa::string scfa::STR_Chop(
  const StrArg str,
  const char chr
)
{
  if (str && *str) {
    int size = strlen(str);
    if (!chr || str[size - 1] == chr) {
      --size;
    }
    return fa::string{str, &str[size]};
  } else {
    return fa::string{""};
  }
}

/// Added in our engine implementation (`res_LowerInPlace`, String.h): STR_ToLower and STR_CanonizeFilename
/// edit one copy in place.
bool scfa::str_LowerInPlace = true;

/**
 * Produces one lowercase ASCII copy of the input string. Writing that as the signed `c - 'A' <= 25` made it fire for
 * every byte below 'A' as well, which turned ':' into 'Z' and '.' into 'N'.
 */
fa::string scfa::STR_ToLower(
  StrArg str
)
{
  fa::string builder{};
  if (!str_LowerInPlace) {
    builder.reserve(strlen(str));
    for (char c = *str; c != '\0'; c = *++str) {
      if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
      }
      builder.append(1, c);
    }
    return builder;
  }

  // Added in our engine implementation (res_LowerInPlace): copied whole and lowered in place;
  // appending one character at a time was a fifth of blueprint loading, through the path lookups
  // that canonize every name.
  builder.assign_owned(std::string_view(str, strlen(str)));
  char* const text = builder.raw_data_mut_unsafe();
  for (std::size_t i = 0; i < builder.size(); ++i) {
    if (text[i] >= 'A' && text[i] <= 'Z') {
      text[i] += 'a' - 'A';
    }
  }
  return builder;
}

/**
 * Produces one uppercase ASCII copy of the input string.
 */
fa::string scfa::STR_ToUpper(
  StrArg str
)
{
  fa::string builder{};
  builder.reserve(strlen(str));
  for (char c = *str; c != '\0'; c = *++str) {
    if (c >= 'a' && c <= 'z') {
      c -= 'a' - 'A';
    }
    builder.append(1, c);
  }
  return builder;
}

void scfa::STR_NormalizeFilenameLowerSlash(
  fa::string& inOut
)
{
  for (std::size_t i = 0; i < inOut.size(); ++i) {
    char ch = inOut[i];
    if (ch >= 'A' && ch <= 'Z') {
      ch = static_cast<char>(ch + ('a' - 'A'));
    }
    if (ch == '\\') {
      ch = '/';
    }
    inOut[i] = ch;
  }
}

void scfa::STR_NormalizeFilenameLowerSlash(
  std::string& inOut
)
{
  for (std::size_t i = 0; i < inOut.size(); ++i) {
    char ch = inOut[i];
    if (ch >= 'A' && ch <= 'Z') {
      ch = static_cast<char>(ch + ('a' - 'A'));
    }
    if (ch == '\\') {
      ch = '/';
    }
    inOut[i] = ch;
  }
}

/**
 * Initializes destination string into empty SSO state, then canonicalizes one
 * filename/path token to lowercase backslash form.
 */
fa::string* scfa::STR_InitFilename(
  fa::string* const out,
  const StrArg in
)
{
  if (out == nullptr) {
    return nullptr;
  }

  out->tidy(false, 0U);
  STR_CanonizeFilename(out, in);
  return out;
}

fa::string* scfa::STR_SetFilename(
  fa::string* const out,
  const StrArg in
)
{
  return STR_InitFilename(out, in);
}

/**
 * Routes one source filename string through `STR_SetFilename` into `out`.
 */
fa::string* scfa::STR_CopyFilename(
  fa::string* const out,
  const fa::string* const filename
)
{
  return STR_SetFilename(out, filename->raw_data_unsafe());
}

/**
 * Lowercases one path and normalizes `/` separators to `\\`.
 */
void scfa::STR_CanonizeFilename(
  fa::string* const out,
  const StrArg in
)
{
  if (out == nullptr) {
    return;
  }

  if (!str_LowerInPlace) {
    out->assign_owned(STR_ToLower(in ? in : "").view());
    for (std::size_t i = 0; i < out->size(); ++i) {
      if ((*out)[i] == '/') {
        (*out)[i] = '\\';
      }
    }
    return;
  }

  // Added in our engine implementation (res_LowerInPlace): one copy, lowered and separated in
  // place, rather than through a lowered temporary. A source inside `out` itself is already in
  // place: assigning would free it first.
  const char* const source = in ? in : "";
  const char* const current = out->raw_data_unsafe();
  if (source < current || source > current + out->size()) {
    out->assign_owned(std::string_view(source, strlen(source)));
  } else if (source != current) {
    out->assign_owned(std::string(source));
  }
  char* const text = out->raw_data_mut_unsafe();
  for (std::size_t i = 0; i < out->size(); ++i) {
    if (text[i] >= 'A' && text[i] <= 'Z') {
      text[i] += 'a' - 'A';
    } else if (text[i] == '/') {
      text[i] = '\\';
    }
  }
}

/**
 * Skips leading ASCII whitespace bytes, copies the remaining text, then trims
 * trailing ASCII whitespace bytes from the copied buffer.
 */
fa::string scfa::STR_TrimWhitespace(
  StrArg str
)
{
  fa::string builder{};
  if (str != nullptr) {
    const char* cursor = str;
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') {
      ++cursor;
    }
    builder = cursor;

    std::size_t trimmedSize = builder.size();
    while (trimmedSize != 0) {
      const char c = builder[trimmedSize - 1];
      if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
        break;
      }
      --trimmedSize;
    }
    builder.resize(trimmedSize);
  }
  return builder;
}

/**
 * Starts one varargs lane at `fmt` and forwards formatting through `STR_Va`.
 */
fa::string scfa::STR_Printf(
  const char* fmt,
  ...
)
{
  va_list va;
  va_start(va, fmt);
  const char* forwardedFormat = fmt;
  const fa::string ret = STR_Va(forwardedFormat, va);
  va_end(va);
  return ret;
}

/**
 * Formats one vararg message into a 256-byte stack buffer first, then retries
 * in a growable heap buffer until `_vsnprintf` returns a concrete length.
 */
fa::string scfa::STR_Va(
  const char*& fmt,
  va_list va
)
{
  // Build through fa::string's concatenation path, not append().
  //
  // fa::string is the legacy non-owning wrapper: it holds an inline buffer
  // of 15 chars and never reallocates, so append() returns false and copies
  // nothing once mySize + n exceeds myRes. Formatted diagnostics are almost
  // always longer than 15 characters, so appending into a default-constructed
  // string silently produced an empty result - every Logf/Die/exception
  // message the engine formatted came out blank.
  //
  // Concatenation is the wrapper's supported route for longer strings.
  // `std::vsnprintf` here is the C99/UCRT function, which instead returns the
  // length the message WOULD have needed and only returns negative on an
  // encoding error. Comparing it against -1 therefore reports "it fit" for
  // every message longer than the buffer, and the length handed to the string
  // then runs off the end of the 256-byte stack array -- an out-of-bounds read
  // on any long diagnostic (a nested Lua lazy-var error clears 255 characters
  // easily).
  const auto didNotFit = [](const int written, const std::size_t capacity) {
    return written < 0 || static_cast<std::size_t>(written) >= capacity;
  };

  // Each pass formats from its own copy of `va`: a va_list is consumed by the call that reads
  // it (on System V x64 it is a cursor into the register save area; on Windows a pointer the
  // callee copies, so there the copy changes nothing).
  char stackBuffer[256]{};
  va_list attempt;
  va_copy(attempt, va);
  int formattedLength = std::vsnprintf(stackBuffer, sizeof(stackBuffer), fmt, attempt);
  va_end(attempt);
  if (didNotFit(formattedLength, sizeof(stackBuffer))) {
    fa::vector<char> dynamicBuffer{};
    std::size_t capacity = sizeof(stackBuffer);
    do {
      capacity *= 2;
      dynamicBuffer.resize(capacity, 0);
      va_copy(attempt, va);
      formattedLength = std::vsnprintf(dynamicBuffer.data(), capacity, fmt, attempt);
      va_end(attempt);
      if (formattedLength < 0) {
        // `_vsnprintf` only ever returned -1 for truncation. The C99 function
        // also returns negative for a genuine encoding error, which would spin
        // here forever; there is no message to recover in that case.
        return fa::string{};
      }
    } while (didNotFit(formattedLength, capacity));

    return fa::string{} + std::string_view(dynamicBuffer.data(), static_cast<std::size_t>(formattedLength));
  }

  return fa::string{} + std::string_view(stackBuffer, static_cast<std::size_t>(formattedLength));
}
