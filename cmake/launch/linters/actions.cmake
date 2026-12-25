# The steps that the workflows share (.github/actions): what an attacker could do with them. https://docs.zizmor.sh/audits/
# actionlint reads workflows only.
scfa_lint_files(".github/actions/*/action.yml" ".github/actions/*/action.yaml")
scfa_lint_settings(.github/zizmor.yml)
scfa_lint_check(zizmor
  FINDING "^::[a-z]+ file=([^,]+),line=([0-9]+),title=(.*)$"
  COMMAND <programs>/bin/zizmor --offline --persona auditor --config .github/zizmor.yml --no-progress --quiet
    --format github)
include("${CMAKE_CURRENT_LIST_DIR}/programs/yamlfmt.cmake")
