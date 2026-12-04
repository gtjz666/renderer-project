param([string]$Executable = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (-not $Executable) { $Executable = Join-Path $root 'build/clion-release/renderer_lab.exe' }
Push-Location $root
try {
    $cases = @(
        @{ Name = 'model-reference'; Extra = @('--demo','model') },
        @{ Name = 'model-repeat'; Extra = @('--demo','model') },
        @{ Name = 'model-english'; Extra = @('--demo','model','--language','en') },
        @{ Name = 'cel-shading'; Extra = @('--demo','toon') },
        @{ Name = 'water-surface'; Extra = @('--demo','water') },
        @{ Name = 'no-reflection'; Extra = @('--demo','water','--reflection','0') },
        @{ Name = 'low-quality'; Extra = @('--demo','water','--quality','low') },
        @{ Name = 'model-isolated'; Extra = @('--demo','model','--water','1','--toon','1','--outline','1') }
    )
    foreach ($case in $cases) {
        & $Executable --hidden --frames 180 --freeze --no-ui --capture "captures/$($case.Name).png" @($case.Extra)
        if ($LASTEXITCODE -ne 0) { throw "GPU run failed: $($case.Name)" }
    }
    $reference = (Get-FileHash captures/model-reference.png).Hash
    if ($reference -ne (Get-FileHash captures/model-repeat.png).Hash) { throw 'Frozen replay is not deterministic on this setup' }
    if ($reference -ne (Get-FileHash captures/model-isolated.png).Hash) { throw 'Unrelated effects leaked into model page' }
    if ($reference -ne (Get-FileHash captures/model-english.png).Hash) { throw 'Language changed the rendered subject' }
    if ((Get-FileHash captures/water-surface.png).Hash -eq (Get-FileHash captures/no-reflection.png).Hash) { throw 'Reflection toggle has no effect' }
    foreach ($name in @('cel-shading','water-surface','no-reflection','low-quality')) {
        if ($reference -eq (Get-FileHash "captures/$name.png").Hash) { throw "Toggle has no image effect: $name" }
    }
    & $Executable --hidden --frames 150 --smoke --capture captures/state-switching.png
    if ($LASTEXITCODE -ne 0) { throw 'Resize/state switching run failed' }
    & $Executable --hidden --frames 720 --freeze --no-ui --demo water --benchmark benchmark-results/validation.csv
    if ($LASTEXITCODE -ne 0) { throw 'CSV run failed' }
    $rows = @(Import-Csv benchmark-results/validation.csv)
    if ($rows.Count -ne 600) { throw 'Expected 600 post-warmup samples' }
    $validGpu = @($rows | Where-Object { [double]$_.gpu_total_ms -gt 0 })
    if ($validGpu.Count -lt 300) { throw 'Insufficient positive asynchronous GPU samples' }
    Write-Output "PASS: frozen replay, effect toggles, resize, and 600-frame CSV ($($validGpu.Count) GPU samples)."
} finally { Pop-Location }
