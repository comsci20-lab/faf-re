# Runs PSScriptAnalyzer for cmake/launch/linters/powershell.cmake: `check` prints the findings of the files, `list` the
# files that its formatter would change, and `text` one file as the formatter writes it.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Module,
    [Parameter(Mandatory)][ValidateSet('check', 'list', 'text')][string]$Action,
    [Parameter(Mandatory, ValueFromRemainingArguments)][string[]]$Files
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $Module 'PSScriptAnalyzer.psd1')
$settings = Join-Path $PSScriptRoot 'PSScriptAnalyzerSettings.psd1'
$layout = @('PSPlaceOpenBrace', 'PSPlaceCloseBrace', 'PSUseConsistentIndentation', 'PSUseConsistentWhitespace',
    'PSUseCorrectCasing') # the formatter's
foreach ($file in $Files) {
    if ($Action -eq 'check') {
        foreach ($finding in Invoke-ScriptAnalyzer -Path $file -Settings $settings -ExcludeRule $layout) {
            $text = $finding.Message -replace '\s+', ' '
            [Console]::Out.WriteLine("${file}:$($finding.Line): $text [$($finding.RuleName)]")
        }
        continue
    }
    $before = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $file).Path)
    $after = Invoke-Formatter -ScriptDefinition $before -Settings $settings
    if ($Action -eq 'text') {
        [Console]::Out.Write($after)
    } elseif ($after -cne $before) {
        [Console]::Out.WriteLine("differs: $file")
    }
}
