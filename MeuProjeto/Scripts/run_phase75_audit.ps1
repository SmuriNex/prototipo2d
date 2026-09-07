param(
    [string[]]$Tests = @('Phase7ABTest','Phase7CDTest','Phase7EFTest','Phase7GHTest','PowerfulFamilyV2Test','RoundTableV2Test','SteamV2Test','PharaohV2Test','Phase6CManaTest','Phase6CIntegrationTest','Phase4BoardSpatialInteractionTest','Phase5CombatCoreTest'),
    [string]$Batch = 'Baseline',
    [int]$TimeoutSeconds = 180
)
$ErrorActionPreference = 'Stop'
$auditRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$auditProject = Join-Path $auditRoot 'MeuProjeto\MeuProjeto.uproject'
$auditEditor = 'C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe'
$outputDirectory = Join-Path $auditRoot ('TestLogs\Rework25D\Phase75\' + $Batch)
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
$results = @()
foreach ($test in $Tests) {
    if ($test -notmatch '^[A-Za-z0-9]+$') { throw 'Invalid test flag' }
    $logPath = Join-Path $outputDirectory ($test + '.log')
    if (Test-Path -LiteralPath $logPath) { throw "Evidence already exists; use a new batch: $logPath" }
    $arguments = @('"' + $auditProject + '"', '/Game/Core/L_Board25D_Prototype', '-game', '-RenderOffscreen', '-unattended', '-NoSplash', '-NoSound', '-windowed', '-ForceRes', '-ResX=1280', '-ResY=720', ('-' + $test), ('-AbsLog="' + $logPath + '"'))
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath $auditEditor -ArgumentList $arguments -WindowStyle Hidden -PassThru
    $peakWorkingSet = 0L
    $timedOut = $false
    while (-not $process.WaitForExit(1000)) {
        $process.Refresh()
        $peakWorkingSet = [Math]::Max($peakWorkingSet, $process.WorkingSet64)
        if ($timer.Elapsed.TotalSeconds -gt $TimeoutSeconds) {
            $timedOut = $true
            Stop-Process -Id $process.Id
            break
        }
    }
    $timer.Stop()
    $text = if (Test-Path -LiteralPath $logPath) { Get-Content -LiteralPath $logPath -Raw -Encoding UTF8 } else { '' }
    $success = @([regex]::Matches($text, '(?m)^.*(?:_SUCCESS:|_VALIDATION_SUCCESS:).*$') | ForEach-Object { $_.Value.Trim() })
    $failures = @([regex]::Matches($text, '(?m)^.*(?:_FAILED:|Assertion failed|Fatal error|Unhandled Exception|Ensure condition failed).*$') | ForEach-Object { $_.Value.Trim() })
    $result = [pscustomobject]@{ Test=$test; ExitCode=$process.ExitCode; TimedOut=$timedOut; Seconds=[Math]::Round($timer.Elapsed.TotalSeconds,2); PeakWorkingSetMB=[Math]::Round($peakWorkingSet/1MB,1); SuccessMarkers=$success; FailureMarkers=$failures; Log=$logPath }
    $results += $result
    $results | ConvertTo-Json -Depth 5 | Out-File -LiteralPath (Join-Path $outputDirectory 'results.json') -Encoding UTF8
    Write-Output ("AUDIT_PROCESS: Test={0} Exit={1} Timeout={2} Seconds={3} Failures={4}" -f $test,$process.ExitCode,$timedOut,$result.Seconds,$failures.Count)
    $success | Where-Object { $_ -match 'TEST_SUCCESS|VALIDATION_SUCCESS' } | Select-Object -Last 1 | Write-Output
    $failures | Write-Output
    if ($timedOut -or $failures.Count -gt 0) { Write-Output "AUDIT_REVIEW_REQUIRED: $test" }
}
