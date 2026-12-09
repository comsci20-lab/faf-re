// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition (dedicated-server plan WPL.4, WPR.11): the folder prompt of
// CArmyStats::DumpStats (the wxDirDialog at 0x0070C438 in the binary), moved out
// of the sim's CArmyStats.cpp and installed through moho::sSnapshotDirectoryPrompt
// before main. CArmyStats.cpp restores the sim's 24-bit x87 precision after it
// returns, as before. The picker is the system's through the window system since
// issue #411 (platform::window::PickFolder); a cancel writes no snapshot, and without a window
// system nothing is asked and the default folder stays.

#include <string>

#include "legacy/containers/String.h"
#include "moho/sim/CArmyStats.h"
#include "platform/Window.h"

namespace
{
  bool PromptSnapshotDirectory(
    fa::string& directory
  )
  {
    // Without a window system (headless, the dedicated server) nothing is asked and the default stays:
    // the snapshot is written there, as before.
    if (!platform::window::IsInitialized()) {
      return true;
    }
    std::string folder = directory.c_str();
    if (!platform::window::PickFolder("Dump snap shot data to", folder)) {
      return false;
    }
    directory.assign(folder.c_str(), 0, fa::string::npos);
    return true;
  }

  [[maybe_unused]] const bool gSnapshotDirectoryPromptSet =
    (moho::sSnapshotDirectoryPrompt = &PromptSnapshotDirectory, true);
} // namespace
