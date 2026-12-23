// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "scfa/core/diagnostics/CommandLineRedact.h"

namespace scfa::diag
{
  namespace
  {
    /// An option whose values hold a secret: `hidden` has bit N set when value N (from 0) is hidden.
    struct SSecretOption
    {
      std::string_view name;
      unsigned values;
      unsigned hidden;
    };

    constexpr SSecretOption kSecretOptions[] = {
      {"/telemetrytoken", 1u, 0b1u},
      {"/servertoken", 1u, 0b1u},
      {"/scfahandoff", 2u, 0b10u}, // the address stays, the nonce goes
    };

    [[nodiscard]] bool IsSpace(
      const char c
    ) noexcept
    {
      return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    }

    [[nodiscard]] char Lower(
      const char c
    ) noexcept
    {
      return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }

    /// The word without its quotes equals `name`, in any case.
    [[nodiscard]] bool WordIs(
      const std::string_view word,
      const std::string_view name
    ) noexcept
    {
      std::size_t at = 0;
      for (const char c : word) {
        if (c == '"') {
          continue;
        }
        if (at == name.size() || Lower(c) != name[at]) {
          return false;
        }
        ++at;
      }
      return at == name.size();
    }

    void ToFile(
      const char* const piece,
      const std::size_t length,
      void* const context
    )
    {
      (void)std::fwrite(piece, 1, length, static_cast<std::FILE*>(context));
    }

    void ToString(
      const char* const piece,
      const std::size_t length,
      void* const context
    )
    {
      static_cast<std::string*>(context)->append(piece, length);
    }
  } // namespace

  void RedactCommandLine(
    const std::string_view commandLine,
    const RedactSink sink,
    void* const context
  )
  {
    if (sink == nullptr) {
      return;
    }
    const SSecretOption* option = nullptr; // the secret option whose values come next
    unsigned valueIndex = 0;
    std::size_t at = 0;
    while (at < commandLine.size()) {
      const std::size_t spaceStart = at;
      while (at < commandLine.size() && IsSpace(commandLine[at])) {
        ++at;
      }
      if (at != spaceStart) {
        sink(commandLine.data() + spaceStart, at - spaceStart, context);
      }
      if (at == commandLine.size()) {
        break;
      }
      // A word runs to the next space outside quotes, as Windows splits a command line: a quote after an odd number of
      // backslashes is part of the word (platform/CommandLineQuote.h writes an argument's quote that way).
      const std::size_t wordStart = at;
      bool quoted = false;
      std::size_t backslashes = 0;
      while (at < commandLine.size() && (quoted || !IsSpace(commandLine[at]))) {
        if (commandLine[at] == '"' && backslashes % 2 == 0) {
          quoted = !quoted;
        }
        backslashes = commandLine[at] == '\\' ? backslashes + 1 : 0;
        ++at;
      }
      const std::string_view word = commandLine.substr(wordStart, at - wordStart);

      // The words after a secret option are its values even when they start with `/`: a secret may.
      if (option != nullptr) {
        const bool hide = (option->hidden & (1u << valueIndex)) != 0u;
        if (hide) {
          sink(kRedactedValue.data(), kRedactedValue.size(), context);
        } else {
          sink(word.data(), word.size(), context);
        }
        if (++valueIndex == option->values) {
          option = nullptr;
        }
        continue;
      }
      sink(word.data(), word.size(), context);
      for (const SSecretOption& secret : kSecretOptions) {
        if (WordIs(word, secret.name)) {
          option = &secret;
          valueIndex = 0;
          break;
        }
      }
    }
  }

  void WriteRedactedCommandLine(
    std::FILE* const file,
    const std::string_view commandLine
  ) noexcept
  {
    if (file != nullptr) {
      RedactCommandLine(commandLine, &ToFile, file);
    }
  }

  std::string RedactedCommandLine(
    const std::string_view commandLine
  )
  {
    std::string out;
    out.reserve(commandLine.size());
    RedactCommandLine(commandLine, &ToString, &out);
    return out;
  }

  bool IsSecretOption(
    const std::string_view option
  ) noexcept
  {
    for (const SSecretOption& secret : kSecretOptions) {
      if (WordIs(option, secret.name)) {
        return true;
      }
    }
    return false;
  }
} // namespace scfa::diag
