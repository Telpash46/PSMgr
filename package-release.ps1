param(
    [string]$BuildDir = 'build-mingw',
    [string]$SiteDownloads = 'D:\coding\pmgrs\public\downloads',
    [string]$VersionJson = 'D:\coding\pmgrs\public\version.json'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$target = if ([IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $root $BuildDir }
$exe = Join-Path $target 'PassVault.exe'
$stage = Join-Path $root 'release-stage'
$zip = Join-Path $SiteDownloads 'PSMgr-portable.zip'
$setup = Join-Path $SiteDownloads 'PSMgr-setup.exe'
$iss = Join-Path $root 'installer\PSMgr.iss'

if (-not (Test-Path -LiteralPath $exe)) { throw "Not found: $exe" }
if (-not (Test-Path -LiteralPath $iss)) { throw "Not found: $iss" }
if (-not (Test-Path -LiteralPath $SiteDownloads)) {
    New-Item -ItemType Directory -Path $SiteDownloads -Force | Out-Null
}

Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path $stage -Force | Out-Null

try {
    Copy-Item -LiteralPath $exe -Destination $stage -Force
    Get-ChildItem -LiteralPath $target -Filter '*.dll' -File | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $stage -Force
    }

    $pluginDirs = @('generic', 'imageformats', 'networkinformation', 'platforms',
                    'sqldrivers', 'styles', 'tls', 'resources')
    foreach ($name in $pluginDirs) {
        $source = Join-Path $target $name
        if (Test-Path -LiteralPath $source) {
            Copy-Item -LiteralPath $source -Destination $stage -Recurse -Force
        }
    }

    Remove-Item -LiteralPath $zip -Force -ErrorAction SilentlyContinue
    Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip `
        -CompressionLevel Optimal -Force

    $zipHash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
    $zipSize = (Get-Item -LiteralPath $zip).Length

    $iscc = @(
        'C:\Users\Pavel\AppData\Local\Programs\Inno Setup 6\ISCC.exe',
        'C:\Program Files (x86)\Inno Setup 6\ISCC.exe',
        'C:\Program Files\Inno Setup 6\ISCC.exe'
    ) | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1

    if (-not $iscc) {
        $cmd = Get-Command ISCC.exe -ErrorAction SilentlyContinue
        if ($cmd) { $iscc = $cmd.Source }
    }
    if (-not $iscc) {
        throw 'Inno Setup compiler not found. Install it with: winget install --id JRSoftware.InnoSetup'
    }

    Remove-Item -LiteralPath $setup -Force -ErrorAction SilentlyContinue
    & $iscc $iss "/DSiteDownloads=$SiteDownloads"
    if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed with exit code $LASTEXITCODE" }
    if (-not (Test-Path -LiteralPath $setup)) { throw "Compiler did not create: $setup" }

    $setupHash = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLowerInvariant()
    $setupSize = (Get-Item -LiteralPath $setup).Length

    if (Test-Path -LiteralPath $VersionJson) {
        $json = Get-Content -LiteralPath $VersionJson -Raw -Encoding UTF8 | ConvertFrom-Json
        $json.files.windows.sha256 = $zipHash
        $json.files.windows.size = $zipSize

        if (-not $json.files.installer) {
            $json.files | Add-Member -NotePropertyName installer -NotePropertyValue ([ordered]@{
                url = '/downloads/PSMgr-setup.exe'
                filename = 'PSMgr-setup.exe'
                sha256 = ''
                size = 0
            })
        }
        if (-not $json.files.installer.url) { $json.files.installer.url = '/downloads/PSMgr-setup.exe' }
        if (-not $json.files.installer.filename) { $json.files.installer.filename = 'PSMgr-setup.exe' }
        $json.files.installer.sha256 = $setupHash
        $json.files.installer.size = $setupSize

        function JsonString([string]$value) {
            return ConvertTo-Json -InputObject $value -Compress
        }
        $noteLines = @($json.notes | ForEach-Object {
            '    ' + (JsonString ([string]$_))
        })
        $notesBody = if ($noteLines.Count -gt 0) {
            "`n" + ($noteLines -join ",`n") + "`n"
        } else {
            ''
        }

        $lines = @(
            '{'
            '  "version": ' + (JsonString $json.version) + ','
            '  "channel": ' + (JsonString $json.channel) + ','
            '  "publishedAt": ' + (JsonString $json.publishedAt) + ','
            '  "notes": [' + $notesBody + '  ],'
            '  "minimumVersion": ' + (JsonString $json.minimumVersion) + ','
            '  "files": {'
            '    "windows": {'
            '      "url": ' + (JsonString $json.files.windows.url) + ','
            '      "filename": ' + (JsonString $json.files.windows.filename) + ','
            '      "sha256": ' + (JsonString $json.files.windows.sha256) + ','
            '      "size": ' + $json.files.windows.size
            '    },'
            '    "installer": {'
            '      "url": ' + (JsonString $json.files.installer.url) + ','
            '      "filename": ' + (JsonString $json.files.installer.filename) + ','
            '      "sha256": ' + (JsonString $json.files.installer.sha256) + ','
            '      "size": ' + $json.files.installer.size
            '    }'
            '  }'
            '}'
        )
        $jsonText = $lines -join "`n"
        $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
        [System.IO.File]::WriteAllText($VersionJson, $jsonText, $utf8NoBom)
        $null = Get-Content -LiteralPath $VersionJson -Raw -Encoding UTF8 | ConvertFrom-Json
        Write-Host "Updated $VersionJson"
    }

    Write-Host "ZIP: $zip"
    Write-Host "ZIP SHA256: $zipHash"
    Write-Host ("ZIP SIZE: {0} bytes ({1:N1} MB)" -f $zipSize, ($zipSize / 1MB))
    Write-Host "SETUP: $setup"
    Write-Host "SETUP SHA256: $setupHash"
    Write-Host ("SETUP SIZE: {0} bytes ({1:N1} MB)" -f $setupSize, ($setupSize / 1MB))
} finally {
    Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
}
