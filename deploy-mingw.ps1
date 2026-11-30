param(
    [string]$BuildDir = "build-mingw",
    [string]$MingwBin = "C:\msys64\mingw64\bin"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$target = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
$exe = Join-Path $target "PassVault.exe"
$objdump = Join-Path $MingwBin "objdump.exe"

if (-not (Test-Path $exe)) { throw "Not found: $exe" }
if (-not (Test-Path $objdump)) { throw "Not found: $objdump" }

# Qt DLLs and plugins first.
$deployTool = Join-Path $MingwBin "windeployqt6.exe"
if (-not (Test-Path $deployTool)) { throw "Not found: $deployTool" }
& $deployTool --release --no-translations --no-system-d3d-compiler $exe
if ($LASTEXITCODE -ne 0) { throw "windeployqt6 failed with exit code $LASTEXITCODE" }

# Qt does not deploy the compiler runtime or MinGW transitive dependencies.
# Copy every non-Windows DLL referenced by anything in the build folder,
# repeating because freshly copied DLLs can have their own dependencies.
for ($pass = 1; $pass -le 8; $pass++) {
    $script:copied = 0
    Get-ChildItem $target -Recurse -Filter *.dll | ForEach-Object {
        & $objdump -p $_.FullName | Select-String "DLL Name" | ForEach-Object {
            $name = ($_.Line -replace ".*DLL Name:\s*", "").Trim()
            if (-not $name -or $name -match "^API-") { return }
            if (Test-Path (Join-Path $target $name)) { return }
            if (Test-Path (Join-Path "C:\Windows\System32" $name)) { return }
            $source = Join-Path $MingwBin $name
            if (Test-Path $source) {
                Copy-Item $source (Join-Path $target $name) -Force
                Write-Host "Copied $name"
                $script:copied++
            }
        }
    }
    if ($script:copied -eq 0) { break }
}

# The app uses SQLite only; drop optional SQL drivers with external DLL deps.
Remove-Item (Join-Path $target "sqldrivers\qsqlibase.dll"),
            (Join-Path $target "sqldrivers\qsqlmysql.dll"),
            (Join-Path $target "sqldrivers\qsqlpsql.dll") -ErrorAction SilentlyContinue

$missing = @()
Get-ChildItem $target -Recurse -Filter *.dll | ForEach-Object {
    & $objdump -p $_.FullName | Select-String "DLL Name" | ForEach-Object {
        $name = ($_.Line -replace ".*DLL Name:\s*", "").Trim()
        if (-not $name -or $name -match "^API-") { return }
        if (-not (Test-Path (Join-Path $target $name)) -and
            -not (Test-Path (Join-Path "C:\Windows\System32" $name))) {
            $missing += $name
        }
    }
}
if ($missing.Count -gt 0) {
    throw "Unresolved DLL dependencies: $($missing | Sort-Object -Unique -join ', ')"
}

Write-Host "Deployment complete: $exe"
