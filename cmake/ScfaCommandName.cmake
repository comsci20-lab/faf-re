# The name of the command, and what recognizes the names that it had, for what an earlier one of these commands made.
#
# Scripts of the shell and of cmd cannot read this file, so they and the guides write the name out.
# tests/launch/EntryRules.cpp finds each that writes another one.
#
# Engine addition: https://github.com/Draiget/scfa-re/issues/610

set(SCFA_COMMAND_NAME scfa)
# A regular expression: launch/scfa-re, scfa-re and today's.
set(SCFA_COMMAND_EACH_NAME "(launch[/\\])?scfa(-re)?")
set(SCFA_COMMAND_OLD_PROGRAMS scfa-re) # of `path`, in the same folder
