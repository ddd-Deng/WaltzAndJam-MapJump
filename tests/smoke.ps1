#Requires -Version 7.0
# Exercise the release ZIP in an isolated fake install. No game files or Unity session required.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$zip = Join-Path $root 'dist/WaltzAndJam-MapJump.zip'
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash
if ($hash -ne (Get-Content -LiteralPath "$zip.sha256").Split(' ')[0]) { throw 'Checksum mismatch' }
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    $names = ($archive.Entries.FullName | Sort-Object) -join ';'
    if ($names -cne 'LICENSE;MapJump.exe;QuickStart.txt') { throw "Unexpected contents $names" }
} finally { $archive.Dispose() }

$base = Join-Path $root ('build/smoke-' + [guid]::NewGuid().ToString('N'))
$game = Join-Path $base '测试 Game'
Expand-Archive -LiteralPath $zip -DestinationPath $game
$exe = Join-Path $game 'MapJump.exe'
function Assert-JumpCheck([int]$expected) {
    $proc = Start-Process -FilePath $exe -ArgumentList '--check' -WorkingDirectory $base -WindowStyle Hidden -PassThru
    if (!$proc.WaitForExit(15000)) { throw '--check timed out' }
    if ($proc.ExitCode -ne $expected) { throw "Expected $expected but received $($proc.ExitCode)" }
}

Assert-JumpCheck 5
$link = Join-Path $game 'MapJump_Data'
if (Test-Path -LiteralPath $link) { throw 'Created a junction outside a game install' }
$data = [IO.Directory]::CreateDirectory((Join-Path $game 'WaltzAndJam_Data')).FullName
foreach ($name in 'WaltzAndJam.exe','GameAssembly.dll','UnityPlayer.dll','WaltzAndJam_Data/globalgamemanagers') {
    [IO.File]::WriteAllBytes((Join-Path $game $name), [byte[]]@())
}

# One synthetic room, one gate. Text is length-prefixed and padded to a multiple of four.
function Write-Name([string]$value) {
    $bytes = [Text.Encoding]::ASCII.GetBytes($value)
    $writer.Write([int]$bytes.Length)
    $writer.Write($bytes)
    while ($writer.BaseStream.Position % 4) { $writer.Write([byte]0) }
}
$assets = Join-Path $data 'resources.assets'
$writer = [IO.BinaryWriter]::new([IO.File]::Create($assets))
try {
    Write-Name 'GMapSettings'
    $writer.Write([int]1)
    $writer.Write([int]1)
    Write-Name 'TestRoom'
    $writer.Write([byte[]]::new(28))
    1..3 | ForEach-Object { $writer.Write([single]10) }
    $writer.Write([byte[]]::new(12))
    Write-Name 'GWarpSettings'
    $writer.Write([int]1)
    $writer.Write([int]1)
    $writer.Write([int]1)
    Write-Name 'Gate'
    Write-Name 'TestRoom'
    Write-Name 'Marker'
    $writer.Write([byte[]]::new(40))
} finally { $writer.Dispose() }
Assert-JumpCheck 0
if ((Get-Item -LiteralPath $link).LinkType -ne 'Junction') { throw 'Missing junction' }
Assert-JumpCheck 0

$conflict = Join-Path $base 'conflict'
Expand-Archive -LiteralPath $zip -DestinationPath $conflict
$exe = Join-Path $conflict 'MapJump.exe'
foreach ($name in 'WaltzAndJam.exe','GameAssembly.dll','UnityPlayer.dll') {
    Copy-Item -LiteralPath (Join-Path $game $name) -Destination $conflict
}
Copy-Item -LiteralPath $data -Destination $conflict -Recurse
$existing = [IO.Directory]::CreateDirectory((Join-Path $conflict 'MapJump_Data')).FullName
$marker = Join-Path $existing 'keep.txt'
[IO.File]::WriteAllText($marker, 'original')
Assert-JumpCheck 5
if ((Get-Item -LiteralPath $existing).LinkType -or [IO.File]::ReadAllText($marker) -ne 'original') {
    throw 'Existing folder changed'
}
Write-Output 'Passed ZIP, checksum, wrong directory, first launch, second launch and conflict checks.'
