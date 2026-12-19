// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

// Added in our engine implementation: Share to phone, the computer's side (docs/PHONE_SHARE.md). While the launcher's
// Options > Share to phone is on, the computer gives Forged Alliance's files and FAF's game files to the Android app on
// the same network, so the phone needs neither a cable nor a download of FAF's files:
//
// - an HTTP server with LocalSend's download API (protocol v2): POST /api/localsend/v2/prepare-download?pin= answers
//   the files and a session once the PIN is right, GET /api/localsend/v2/download?sessionId=&fileId= sends one, from a
//   Range's first byte on when asked, and leaves the connection open for the next one;
// - every second an announcement in LocalSend's form to LocalSend's multicast group, on a port of our own, so the app
//   lists the computer and LocalSend's own apps don't;
// - a page at / for a phone whose camera read the launcher's QR code (http://<address>:<port>/?pin=): a link into the
//   app with the address and the PIN.
//
// Five wrong PINs stop it, and so do 15 minutes in which no phone asks for anything or downloads a file.

#include <chrono>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace scfa::online
{
  /** The HTTP server's port and the announcements': LocalSend's 53317 plus one. */
  inline constexpr std::uint16_t kPhoneSharePort = 53318;
  /** LocalSend's group: some Android phones take multicast only in 224.0.0.0/24. */
  inline constexpr const char* kPhoneShareGroup = "224.0.0.167";
  /** Wrong PINs that stop the share. */
  inline constexpr int kPhoneShareWrongPins = 5;

  /** A file the computer gives: its name for the app and where it is. */
  struct PhoneShareFile
  {
    /** "fa/<game folder>/..." or "faf/bin/init_faf.lua", "faf/gamedata/<package>.nx2", with forward slashes. */
    std::string name;
    std::filesystem::path path;
    std::uint64_t size = 0;
  };

  /**
   * What the app takes: Forged Alliance's folders below `game` (gamedata, fonts, sounds, movies, maps, in any case,
   * named in lower case as the app lays them out, GameFiles.java), and from FAF's data folder `faf` its init file and
   * the packages the app's download fetches (FafFiles.PACKAGES), by name. An empty `game` or `faf` gives none of its
   * files; a folder that can't be read is an error, not a shorter list.
   */
  [[nodiscard]] std::expected<std::vector<PhoneShareFile>, std::string>
  PhoneShareFiles(const std::filesystem::path& game, const std::filesystem::path& faf);

  /** This computer's IPv4 addresses on a network, the one of its default route first; no loopback or link-local one. */
  [[nodiscard]] std::vector<std::string> PhoneShareAddresses();

  struct PhoneShareSettings
  {
    std::vector<PhoneShareFile> files;
    /** The computer's name in the app's list and on the page. */
    std::string alias;
    /** Six digits; empty draws one. */
    std::string pin;
    /** 0 takes any free port (the tests). */
    std::uint16_t port = kPhoneSharePort;
    /** Where the server listens: on every network, or on 127.0.0.1 alone (the tests, which so need no firewall rule).
     */
    std::string address = "0.0.0.0";
    bool announce = true;
    std::chrono::seconds idle{15 * 60};
  };

  struct PhoneShareState
  {
    bool running = false;
    /** Why it stopped by itself (wrong PINs, no request for a while); empty while it runs and after Stop. */
    std::string stopped;
    std::uint16_t port = 0;
    std::string pin;
    /** The address of the phone that last asked with the PIN or a session; empty before any. */
    std::string phone;
    /** The bytes of files sent since the start, repeats included, and how many of the files went out to their last
     * byte, each counted once however often a phone asked for it. */
    std::uint64_t sent = 0;
    int filesSent = 0;
    /** All files' bytes. */
    std::uint64_t total = 0;
    int files = 0;
    /** Whether the last announcement went out on some network: without one the app lists no computer. */
    bool announcing = false;
  };

  class PhoneShare
  {
  public:
    PhoneShare();
    ~PhoneShare();
    PhoneShare(const PhoneShare&) = delete;
    PhoneShare& operator=(const PhoneShare&) = delete;

    /** Stops a share that runs, then starts this one; why not when the port is taken or the network won't open. */
    [[nodiscard]] std::expected<void, std::string> Start(PhoneShareSettings settings);
    /** Stops it and waits for its threads; a transfer under way ends. */
    void Stop();
    [[nodiscard]] PhoneShareState State() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
  };

  /** An HTTP request's head as the share reads it. */
  struct PhoneShareRequest
  {
    std::string method;
    std::string path;
    /** The query's parameters, percent-decoded. */
    std::map<std::string, std::string> query;
    /** The Host header without its port; empty without one. */
    std::string host;
    /** The User-Agent header; empty without one. */
    std::string userAgent;
    /** "Range: bytes=N-": N. Another range form is no range. */
    std::optional<std::uint64_t> rangeFrom;
    /** Whether the connection may stay open for another request: HTTP/1.1 without "Connection: close". */
    bool keepAlive = false;
  };

  /** The request line and headers up to the empty line; nothing when they aren't HTTP. */
  [[nodiscard]] std::optional<PhoneShareRequest> ParsePhoneShareRequest(std::string_view head);
} // namespace scfa::online
