@{
    IncludeDefaultRules = $true
    Severity = @('Error', 'Warning', 'Information')
    # Scripts that people start in a terminal write to it.
    ExcludeRules = @('PSAvoidUsingWriteHost')
    Rules = @{
        PSAvoidLongLines = @{ Enable = $true; MaximumLineLength = 120 }
        PSAvoidSemicolonsAsLineTerminators = @{ Enable = $true }
        PSAvoidExclaimOperator = @{ Enable = $true }
        PSAlignAssignmentStatement = @{ Enable = $false } # one longer name would change all lines around it
        PSPlaceOpenBrace = @{ Enable = $true; OnSameLine = $true; NewLineAfter = $true; IgnoreOneLineBlock = $true }
        PSPlaceCloseBrace = @{ Enable = $true; NewLineAfter = $false; IgnoreOneLineBlock = $true
            NoEmptyLineBefore = $true
        }
        PSUseConsistentIndentation = @{ Enable = $true; Kind = 'space'; IndentationSize = 4
            PipelineIndentation = 'IncreaseIndentationForFirstPipeline'
        }
        PSUseConsistentWhitespace = @{ Enable = $true; CheckInnerBrace = $true; CheckOpenBrace = $true
            CheckOpenParen = $true; CheckOperator = $true; CheckPipe = $true; CheckSeparator = $true
            CheckParameter = $true; IgnoreAssignmentOperatorInsideHashTable = $true
        }
        PSUseCorrectCasing = @{ Enable = $true }
    }
}
