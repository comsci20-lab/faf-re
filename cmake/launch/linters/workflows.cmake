# The workflows of GitHub: their form and the scripts in them, and what an attacker could do with them.
# https://github.com/rhysd/actionlint/blob/main/docs/checks.md and https://docs.zizmor.sh/audits/
scfa_lint_files(".github/workflows/*.yml" ".github/workflows/*.yaml")
scfa_lint_settings(.shellcheckrc .github/zizmor.yml)
scfa_lint_archive(actionlint
  URL https://github.com/rhysd/actionlint/releases/download/v<release>
  linux-arm64 actionlint_<release>_linux_arm64.tar.gz
  linux-x64 actionlint_<release>_linux_amd64.tar.gz
  macos-arm64 actionlint_<release>_darwin_arm64.tar.gz
  windows-arm64 actionlint_<release>_windows_arm64.zip
  windows-x64 actionlint_<release>_windows_amd64.zip)
# actionlint does not know two things of GitHub yet: `uses: $/<path>`, the action of the workflow's own commit, and
# `cache-mode`. Both are ignored by their error, nothing else.
scfa_lint_check(actionlint
  FINDING "^([^:]+):([0-9]+):[0-9]+: (.*)$"
  COMMAND <actionlint>/actionlint -oneline -no-color -shellcheck <programs>/bin/shellcheck -pyflakes=
    -ignore "specifying.action..[$]/[.]github/actions/"
    -ignore "unexpected key \"cache-mode\" for \"(workflow|job)\" section")
scfa_lint_check(zizmor
  FINDING "^::[a-z]+ file=([^,]+),line=([0-9]+),title=(.*)$"
  COMMAND <programs>/bin/zizmor --offline --persona auditor --config .github/zizmor.yml --no-progress --quiet
    --format github)
include("${CMAKE_CURRENT_LIST_DIR}/programs/yamlfmt.cmake")
