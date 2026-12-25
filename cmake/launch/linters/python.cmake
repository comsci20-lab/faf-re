# Python. The settings of both programs are in ruff.toml: https://docs.astral.sh/ruff/rules/
scfa_lint_files("*.py" "*.pyi" "#!python")
scfa_lint_settings(ruff.toml)
scfa_lint_check(ruff
  FINDING "^([^:]+):([0-9]+):[0-9]+: (.*)$"
  COMMAND <programs>/bin/ruff check --no-cache --quiet --output-format concise)
scfa_lint_format(ruff-format
  DIFFERS "^([^:]+):[0-9]+:[0-9]+: unformatted"
  LIST <programs>/bin/ruff format --no-cache --check --output-format concise
  TEXT <programs>/bin/ruff format --no-cache --quiet --stdin-filename <file> -)
