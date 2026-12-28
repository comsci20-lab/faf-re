// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "online/SimulatingProgram.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "update/Utf8Path.h"

// Added in our engine implementation: see SimulatingProgram.h.

namespace scfa::online
{
  namespace
  {
    // A game of a whole day still ends by itself; the program's own limit is for runs nobody watches.
    constexpr int kLimitMinutes = 24 * 60;
    constexpr int kBeatMs = 100; // the game's ten beats a second

    [[nodiscard]] std::string InFolder(
      const SimulatingProgramSpec& spec,
      const char* const name
    )
    {
      return moho::PathToUtf8(moho::PathFromUtf8(spec.folder) / name);
    }
  } // namespace

  std::string SimulatingProgramLog(
    const SimulatingProgramSpec& spec
  )
  {
    return InFolder(spec, "program.log");
  }

  std::vector<std::string> SimulatingProgramArgs(
    const SimulatingProgramSpec& spec
  )
  {
    std::vector<std::string> args{
      "--label",
      "sim" + std::to_string(spec.uid),
      "--live-match",
      spec.matchFile,
      "--live-uid",
      std::to_string(spec.uid),
      "--live-signal-dir",
      spec.signalFolder,
      "--live-connect-seconds",
      std::to_string(std::max(1, spec.connectSeconds)),
      "--live-host-listen",
      spec.listen,
      // This PC's own game is one of the program's players, and a program the others put out leaves its player in the
      // game, carried by one of them.
      "--live-own-seat",
      "--live-keep-ejected",
      // The first beat waits for this PC's game and the players it carries to load.
      "--live-wait-players",
      std::to_string(std::max(1, spec.waitPlayersSeconds)),
      "--live-eject-seconds",
      std::to_string(std::max(1, spec.ejectSeconds)),
      "--pace",
      std::to_string(kBeatMs),
      "--timeout",
      std::to_string(kLimitMinutes),
      "--record",
      spec.recording.empty() ? InFolder(spec, "game.scfareplay") : spec.recording,
    };
    if (!spec.bindAddress.empty()) {
      args.push_back("--live-bind");
      args.push_back(spec.bindAddress);
    }
    if (!spec.tunnel.empty()) {
      args.push_back("--live-tunnel");
      args.push_back(spec.tunnel);
    }
#if SCFA_PLATFORM_POSIX
    // The program ends itself once this game is gone, however it went; on Windows the child's job object does that.
    args.push_back("--live-parent");
    args.push_back(std::to_string(platform::process::CurrentProcessId()));
#endif
    args.insert(args.end(), spec.engineArgs.begin(), spec.engineArgs.end());
    args.push_back("/nobugreport");
    args.push_back("/nosound");
    args.push_back("/log");
    args.push_back(SimulatingProgramLog(spec));
    return args;
  }

  bool SimulatingProgramServes(
    const std::string& output
  )
  {
    // The program says "LIVE: hosting <n> carried player(s) at <address>" once its port takes players.
    return output.find("LIVE: hosting ") != std::string::npos;
  }

  std::expected<void, std::string> PrepareSimulatingPart(
    const SimulatingProgramSpec& spec
  )
  {
    std::error_code error;
    if (spec.matchFile.empty() || !std::filesystem::exists(moho::PathFromUtf8(spec.matchFile), error)) {
      return std::unexpected("no match file at " + spec.matchFile);
    }
    if (spec.uid <= 0 || spec.listen.empty() || spec.signalFolder.empty() || spec.folder.empty()) {
      return std::unexpected(
        std::string("a simulating program needs the player's id, the address it serves at and its folders")
      );
    }
    for (const std::string* const folder : {&spec.folder, &spec.signalFolder}) {
      std::filesystem::create_directories(moho::PathFromUtf8(*folder), error);
      if (error) {
        return std::unexpected("can't make " + *folder + ": " + error.message());
      }
    }
    return {};
  }

  std::expected<std::unique_ptr<SimulatingProgram>, std::string> SimulatingProgram::Start(
    const SimulatingProgramSpec& spec
  )
  {
    const std::filesystem::path program = moho::PathFromUtf8(spec.program);
    std::error_code error;
    if (spec.program.empty() || !std::filesystem::exists(program, error)) {
      return std::unexpected("no simulating program at " + spec.program);
    }
    if (auto prepared = PrepareSimulatingPart(spec); !prepared) {
      return std::unexpected(prepared.error());
    }
    std::unique_ptr<SimulatingProgram> out(new SimulatingProgram());
    out->mSpec = spec;
    auto child = platform::process::Child::Spawn(
      spec.program, SimulatingProgramArgs(spec), moho::PathToUtf8(program.parent_path()), out->OutputFile()
    );
    if (!child) {
      return std::unexpected(child.error());
    }
    out->mProgram = std::move(*child);
    return out;
  }

  SimulatingProgram::~SimulatingProgram()
  {
    Stop();
  }

  bool SimulatingProgram::Running()
  {
    return mProgram && mProgram->Running();
  }

  bool SimulatingProgram::Serving()
  {
    // Read at most 4 times a second: the game asks every frame while the program loads.
    const auto now = std::chrono::steady_clock::now();
    if (!mServing && now - mOutputReadAt >= std::chrono::milliseconds(250)) {
      mOutputReadAt = now;
      std::ifstream output(moho::PathFromUtf8(OutputFile()), std::ios::binary);
      for (std::string line; !mServing && std::getline(output, line);) {
        mServing = SimulatingProgramServes(line);
      }
    }
    return mServing;
  }

  std::string SimulatingProgram::OutputFile() const
  {
    return InFolder(mSpec, "program.out");
  }

  std::string SimulatingProgram::LastOutputLine() const
  {
    std::ifstream output(moho::PathFromUtf8(OutputFile()), std::ios::binary);
    std::string last;
    for (std::string line; std::getline(output, line);) {
      while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
        line.pop_back();
      }
      if (!line.empty()) {
        last = std::move(line);
      }
    }
    return last;
  }

  void SimulatingProgram::Stop()
  {
    if (mProgram) {
      mProgram->Stop(std::chrono::milliseconds(2000));
      mProgram.reset();
    }
  }
} // namespace scfa::online
