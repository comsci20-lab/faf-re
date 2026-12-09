// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/console/CConAlias.h"

/**
 * Address: 0x0041E600 (FUN_0041E600)
 *
 * const char* name, const char* description, const char* aliasText
 *
 * What it does:
 * Initializes/registers the base command, then copies the expansion text.
 */
moho::CConAlias::CConAlias(
  const char* const name,
  const char* const description,
  const char* const aliasText
)
  : CConCommand(name, description)
  , mAliasText(aliasText)
{}

/**
 * Address: 0x0041E6A0 (FUN_0041E6A0)
 *
 * What it does:
 * Builds expanded alias command text and forwards it into console command execution.
 */
void moho::CConAlias::Handle(
  const fa::vector<fa::string>& args
)
{
  fa::string expandedCommand = mAliasText;
  if (args.size() > 1) {
    expandedCommand += ' ';
    expandedCommand += CON_UnparseCommand(fa::vector<fa::string>(args.begin() + 1, args.end()));
  }

  ExecuteConsoleCommandText(expandedCommand.c_str());
}
