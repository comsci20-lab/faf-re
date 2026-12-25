# Scripts of a POSIX shell and of bash, with or without an ending.
# https://github.com/koalaman/shellcheck/wiki/Optional and https://github.com/mvdan/sh/blob/master/cmd/shfmt/shfmt.1.scd
scfa_lint_files("*.sh" "*.command" "#!sh" "#!bash" "#!dash")
scfa_lint_settings(.shellcheckrc)
scfa_lint_check(shellcheck
  FINDING "^([^:]+):([0-9]+):[0-9]+: (.*)$"
  COMMAND <programs>/bin/shellcheck --format gcc)
scfa_lint_format(shfmt
  DIFFERS "^(.+)$"
  LIST <programs>/bin/shfmt --indent 2 --case-indent --space-redirects --list
  TEXT <programs>/bin/shfmt --indent 2 --case-indent --space-redirects --filename <file>)
