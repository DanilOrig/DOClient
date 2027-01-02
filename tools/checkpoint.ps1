# Контрольные точки DOClient
# Использование:
#   .\checkpoint.ps1 save "label"     - создать контрольную точку (КТ)
#   .\checkpoint.ps1 list             - список КТ
#   .\checkpoint.ps1 restore N        - откатить исходники к КТ N (затем пересобрать)
#
# Что сохраняется: src\, data\, CMakeLists.txt, собранный exe.
# Что НЕ трогается: конфиги пользователя (%APPDATA%\DDNet), личные файлы.

param(
    [Parameter(Position = 0)][string]$Action = "list",
    [Parameter(Position = 1)][string]$Arg = ""
)

$ErrorActionPreference = "Stop"
$Project = "C:\Games\DDNet Master"
$Store = "C:\Users\Dan\DDNet_Checkpoints"
$Exe = Join-Path $Project "build\release\DDNet.exe"

New-Item -ItemType Directory -Path $Store -Force | Out-Null

function Get-Checkpoints {
    Get-ChildItem $Store -Filter "kt-*.zip" | Sort-Object Name
}

switch ($Action) {
    "save" {
        $existing = Get-Checkpoints
        $next = 1
        if ($existing.Count -gt 0) {
            $nums = $existing | ForEach-Object { [int]($_.BaseName -replace '^kt-(\d+).*$', '$1') }
            $next = [int](($nums | Measure-Object -Maximum).Maximum) + 1
        }
        $label = if ($Arg) { $Arg } else { "no-label" }
        $label = ($label -replace '[^\p{L}\p{N}_-]', '_')
        $stamp = Get-Date -Format "yyyyMMdd-HHmmss"
        $name = ("kt-{0:D3}-{1}-{2}" -f $next, $stamp, $label)
        $zip = Join-Path $Store "$name.zip"
        $stage = Join-Path $env:TEMP "kt_stage_$stamp"
        if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
        New-Item -ItemType Directory -Path $stage | Out-Null

        Copy-Item (Join-Path $Project "CMakeLists.txt") $stage -Force
        Copy-Item (Join-Path $Project "src") (Join-Path $stage "src") -Recurse -Force
        Copy-Item (Join-Path $Project "data") (Join-Path $stage "data") -Recurse -Force
        New-Item -ItemType Directory -Path (Join-Path $stage "exe") | Out-Null
        if (Test-Path $Exe) { Copy-Item $Exe (Join-Path $stage "exe\DDNet.exe") -Force }

        $hash = if (Test-Path $Exe) { (Get-FileHash $Exe -Algorithm SHA256).Hash } else { "no-exe" }
        $manifest = @(
            "checkpoint: $name",
            "created: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')",
            "label: $label",
            "exe_sha256: $hash",
            "exe_time: $(if (Test-Path $Exe) { (Get-Item $Exe).LastWriteTime } else { '-' })"
        )
        Set-Content -Path (Join-Path $stage "manifest.txt") -Value $manifest -Encoding UTF8

        Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -CompressionLevel Optimal
        Remove-Item $stage -Recurse -Force
        Write-Output "КТ сохранена: $zip"
        Write-Output ("  exe: {0}" -f $hash.Substring(0, [Math]::Min(16, $hash.Length)))
    }
    "list" {
        $cps = Get-Checkpoints
        if ($cps.Count -eq 0) { Write-Output "Контрольных точек нет."; break }
        foreach ($c in $cps) {
            Write-Output ("{0}  ({1:N1} МБ, {2})" -f $c.BaseName, ($c.Length / 1MB), $c.LastWriteTime)
        }
    }
    "restore" {
        $cps = Get-Checkpoints
        if ($cps.Count -eq 0) { throw "Контрольных точек нет." }
        $target = $null
        if ($Arg -match '^\d+$') {
            $target = $cps | Where-Object { $_.BaseName -match ("^kt-0*" + $Arg + "-") } | Select-Object -Last 1
        } else {
            $target = $cps | Where-Object { $_.BaseName -like "*$Arg*" } | Select-Object -Last 1
        }
        if (-not $target) { throw "КТ не найдена: $Arg" }

        $stage = Join-Path $env:TEMP ("kt_restore_" + (Get-Date -Format "yyyyMMddHHmmss"))
        Expand-Archive -Path $target.FullName -DestinationPath $stage -Force

        if (Test-Path (Join-Path $stage "src")) {
            Remove-Item (Join-Path $Project "src") -Recurse -Force
            Copy-Item (Join-Path $stage "src") (Join-Path $Project "src") -Recurse -Force
        }
        if (Test-Path (Join-Path $stage "data")) {
            Copy-Item (Join-Path $stage "data\*") (Join-Path $Project "data") -Recurse -Force
        }
        if (Test-Path (Join-Path $stage "CMakeLists.txt")) {
            Copy-Item (Join-Path $stage "CMakeLists.txt") (Join-Path $Project "CMakeLists.txt") -Force
        }
        if (Test-Path (Join-Path $stage "exe\DDNet.exe")) {
            Copy-Item (Join-Path $stage "exe\DDNet.exe") $Exe -Force
        }
        Remove-Item $stage -Recurse -Force
        Write-Output "Откат выполнен к: $($target.BaseName)"
        Write-Output "Дальше: пересобрать (cmake --build build --config Release --target game-client)."
    }
    default {
        Write-Output "Использование: checkpoint.ps1 save|list|restore [метка|номер]"
    }
}
