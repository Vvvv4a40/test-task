param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$candidates = @(
    (Join-Path $root (Join-Path $BuildDir (Join-Path $Configuration "touchstone_viewer.exe"))),
    (Join-Path $root (Join-Path $BuildDir "touchstone_viewer.exe"))
)
$exe = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $exe) {
    throw "Executable was not found in build output."
}

$windeployqt = Get-Command "windeployqt.exe" -ErrorAction Stop
& $windeployqt.Source --release --qmldir (Join-Path $root "qml") $exe
