param([string]$Executable = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $Executable) { $Executable = Join-Path $root 'build/clion-release/renderer_lab.exe' }
Push-Location $root
try {
    $cases = @(
        @{ Name = 'toon-water'; Extra = @() },
        @{ Name = 'toon-repeat'; Extra = @() },
        @{ Name = 'smooth-water'; Extra = @('--toon','0','--outline','0') },
        @{ Name = 'no-water'; Extra = @('--water','0') },
        @{ Name = 'no-reflection'; Extra = @('--reflection','0') },
        @{ Name = 'low-quality'; Extra = @('--quality','low') }
    )
    foreach ($case in $cases) {
        & $Executable --hidden --frames 180 --freeze --no-ui --capture "captures/$($case.Name).png" @($case.Extra)
        if ($LASTEXITCODE -ne 0) { throw "GPU run failed: $($case.Name)" }
    }
    $reference = (Get-FileHash captures/toon-water.png).Hash
    if ($reference -ne (Get-FileHash captures/toon-repeat.png).Hash) { throw 'Frozen replay is not deterministic on this setup' }
    foreach ($name in @('smooth-water','no-water','no-reflection','low-quality')) {
        if ($reference -eq (Get-FileHash "captures/$name.png").Hash) { throw "Toggle has no image effect: $name" }
    }
    & $Executable --hidden --frames 150 --smoke --capture captures/state-switching.png
    if ($LASTEXITCODE -ne 0) { throw 'Resize/state switching run failed' }
    & $Executable --hidden --frames 720 --freeze --no-ui --benchmark benchmark-results/validation.csv
    if ($LASTEXITCODE -ne 0) { throw 'CSV run failed' }
    $rows = @(Import-Csv benchmark-results/validation.csv)
    if ($rows.Count -ne 600) { throw 'Expected 600 post-warmup samples' }
    $validGpu = @($rows | Where-Object { [double]$_.gpu_total_ms -gt 0 })
    if ($validGpu.Count -lt 300) { throw 'Insufficient positive asynchronous GPU samples' }
    Write-Output "PASS: frozen replay, effect toggles, resize, and 600-frame CSV ($($validGpu.Count) GPU samples)."
} finally { Pop-Location }
