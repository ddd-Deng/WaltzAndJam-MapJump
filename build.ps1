#Requires -Version 7.2
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    # Windows runners have both MinGW and Strawberry Perl's copy of GCC on PATH.
    $toolchain = (Get-Command g++.exe -CommandType Application | Select-Object -First 1).Source
    $windres = Join-Path (Split-Path -Parent $toolchain) 'windres.exe'
    $target = & $toolchain -dumpmachine
    if ($target -notmatch '^x86_64-w64-mingw32') { throw "Expected x64 MinGW-w64, found $target" }

    $build = [IO.Directory]::CreateDirectory((Join-Path $PSScriptRoot 'build')).FullName
    $dist = [IO.Directory]::CreateDirectory((Join-Path $PSScriptRoot 'dist')).FullName
    & $windres -i assets/app.rc -O coff -o build/app.o
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    $flags = @(
        '-std=c++17', '-O2', '-static', '-municode', '-mwindows', '-Wall', '-Wextra',
        '-Wno-cast-function-type', '-finput-charset=UTF-8', '-Wl,--no-insert-timestamp'
    )
    & $toolchain @flags src/launcher.cpp build/app.o -o build/MapJump.exe -lgdi32
    if ($LASTEXITCODE) { throw 'Launcher compilation failed' }

    $text = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'docs/QuickStart.txt'))
    $guide = Join-Path $build 'QuickStart.txt'
    [IO.File]::WriteAllText($guide, $text.ReplaceLineEndings([Environment]::NewLine), [Text.UTF8Encoding]::new($true))
    $zip = Join-Path $dist 'WaltzAndJam-MapJump.zip'
    $files = @((Join-Path $build 'MapJump.exe'), $guide, (Join-Path $PSScriptRoot 'LICENSE'))
    Compress-Archive -LiteralPath $files -DestinationPath $zip -CompressionLevel Optimal -Force
    $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash.ToLowerInvariant()
    "$hash  $(Split-Path -Leaf $zip)" | Set-Content -LiteralPath "$zip.sha256" -Encoding ascii
    Write-Output "$zip  SHA256 $hash"
} finally {
    Pop-Location
}
