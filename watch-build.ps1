param(
    [string]$Log = (Join-Path $PSScriptRoot 'prepare.log'),
    [int]$Interval = 5
)

while ($true) {
    $lines = if (Test-Path $Log) { Get-Content $Log -Tail 500 } else { @() }
    $stage = $lines | Select-String -Pattern '^\[(\d+)/(\d+)\]\(' | Select-Object -Last 1
    $step = $lines | Select-String -Pattern '\[(\d+)/(\d+)\] (Building|Linking|Generating|Performing|Installing|Copying)' | Select-Object -Last 1
    $done = $lines | Select-String -Pattern 'PREPARE_EXIT=(\d+)' | Select-Object -Last 1

    Clear-Host
    "Log: $Log"
    if ($stage) {
        $g = $stage.Matches[0].Groups
        "Stage: $($g[1].Value)/$($g[2].Value)  $($stage.Line.Trim())"
    } else {
        "Stage: waiting for the first stage"
    }
    if ($step) {
        $g = $step.Matches[0].Groups
        $n = [int]$g[1].Value
        $t = [math]::Max([int]$g[2].Value, 1)
        $pct = [math]::Floor(100 * $n / $t)
        $w = 30
        $f = [math]::Floor($w * $pct / 100)
        "Step:  [" + ('#' * $f) + ('-' * ($w - $f)) + "] $pct%  ($n/$t)  $($step.Line.Trim())"
    }
    if ($done) {
        "FINISHED: exit $($done.Matches[0].Groups[1].Value)"
        break
    }
    "updated $(Get-Date -Format 'HH:mm:ss'), Ctrl+C to stop watching"
    Start-Sleep -Seconds $Interval
}
