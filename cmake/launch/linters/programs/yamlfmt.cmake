# The formatter of the kinds that are YAML. Each of them includes this file.
# https://github.com/google/yamlfmt/blob/main/docs/command-usage.md
scfa_lint_settings(cmake/launch/linters/programs/yamlfmt.cmake cmake/launch/linters/programs/yamlfmt.yml)
scfa_lint_archive(yamlfmt
  URL https://github.com/google/yamlfmt/releases/download/v<release>
  linux-arm64 yamlfmt_<release>_Linux_arm64.tar.gz
  linux-x64 yamlfmt_<release>_Linux_x86_64.tar.gz
  macos-arm64 yamlfmt_<release>_Darwin_arm64.tar.gz
  windows-arm64 yamlfmt_<release>_Windows_arm64.tar.gz
  windows-x64 yamlfmt_<release>_Windows_x86_64.tar.gz)
# -dry with -quiet names the files that differ. -lint -output_format line of yamlfmt 0.21 names every file.
scfa_lint_format(yamlfmt
  DIFFERS "^([^ ].*[.]ya?ml)$"
  LIST <yamlfmt>/yamlfmt -no_global_conf -conf cmake/launch/linters/programs/yamlfmt.yml -dry -quiet
  TEXT <yamlfmt>/yamlfmt -no_global_conf -conf cmake/launch/linters/programs/yamlfmt.yml -in)
