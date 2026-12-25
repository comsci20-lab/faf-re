# path [--remove]: makes `scfa` work in every folder
#
# Group:     Set up this computer
# For:       Typing `scfa` wherever you are, in every shell, without
#            ./ in front. Once on each computer. Inside a checkout it works on
#            that one, elsewhere on the one whose `path` ran last.
# Runs:      Makes a small program that finds the checkout: ~/.local/bin/scfa,
#            on Windows two in %LOCALAPPDATA%\scfa-re\bin, for Git Bash and for
#            the others. When PATH lacks that folder, it adds it: with a line in
#            the start file of your shell (zsh, bash or fish; for another one it
#            prints the line), on Windows in your settings. The checkout itself
#            never goes on PATH. It replaces nothing that it did not make.
# Arguments: --remove    takes all that away again
# Example:   ./scfa path
# Time:      Seconds.
# Results:   What it changed, and whether it works in this terminal or needs a
#            new one.
# Exit:      0, or 1 when something else has the script's name: then it
#            changes nothing.

function(scfa_path)
  if(SCFA_NO_PATH)
    message("${SCFA_NO_PATH}")
    scfa_exit(1)
  endif()
  if(ARGC EQUAL 0)
    scfa_path_add()
  elseif(ARGC EQUAL 1 AND ARGV0 STREQUAL "--remove")
    scfa_path_remove()
  else()
    string(JOIN " " arguments ${ARGV})
    scfa_refuse(path "path takes --remove or nothing, not ${arguments}.")
  endif()
endfunction()
