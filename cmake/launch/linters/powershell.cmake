# PowerShell: https://learn.microsoft.com/powershell/utility-modules/psscriptanalyzer/rules/readme
scfa_lint_files("*.ps1" "*.psm1" "*.psd1" "#!pwsh")
scfa_lint_settings(cmake/launch/linters/PSScriptAnalyzerSettings.psd1 cmake/launch/linters/analyze.ps1)
scfa_lint_needs(pwsh)
scfa_lint_archive(PSScriptAnalyzer
  URL https://www.powershellgallery.com/api/v2/package/PSScriptAnalyzer
  any <release>)
scfa_lint_check(PSScriptAnalyzer
  FINDING "^([^:]+):([0-9]+): (.*)$"
  COMMAND pwsh -NoProfile -NonInteractive -File cmake/launch/linters/analyze.ps1 <PSScriptAnalyzer> check)
scfa_lint_format(Invoke-Formatter
  DIFFERS "^differs: (.+)$"
  LIST pwsh -NoProfile -NonInteractive -File cmake/launch/linters/analyze.ps1 <PSScriptAnalyzer> list
  TEXT pwsh -NoProfile -NonInteractive -File cmake/launch/linters/analyze.ps1 <PSScriptAnalyzer> text <file>)
