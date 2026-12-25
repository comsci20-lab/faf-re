# The words of `help`: the comments at the heads of the commands' files, and the groups that they stand in. scfa.cmake
# prints them, and reference.cmake writes them into docs/reference/COMMAND-REFERENCE.md.
#
# Engine addition: https://github.com/Draiget/scfa-re/issues/610

# Sets <out> to the comment at the head of <file>, without its "# ".
function(scfa_documentation file out)
  file(READ "${file}" text)
  string(REGEX MATCH "^(#[^\n]*\n)+" text "${text}")
  string(REGEX REPLACE "\n# ?" "\n" text "\n${text}")
  string(STRIP "${text}" text)
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# What people want to do, in the order in which they come to it. The line `Group:` of each command names one, and
# README.md and docs/development/COMMANDS.md have the same (CommandRules.EachStandsInItsGroup).
set(SCFA_GROUPS
  "Set up this computer"
  "Get the newest version"
  "Play"
  "Change the engine"
  "Look for faults"
  "Make it faster"
  "Publish"
  "Free space")
