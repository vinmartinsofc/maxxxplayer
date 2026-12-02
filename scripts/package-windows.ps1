[CmdletBinding()]
param(
    [string]$BuildDir = "build-mingw",
    [string]$OutputDir = "dist"
)

$ErrorActionPreference = "Stop"

if ($env:OS -ne "Windows_NT") {
    throw "Windows installer packaging must run on Windows."
}

$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$resolvedBuildDir = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    [System.IO.Path]::GetFullPath($BuildDir)
} else {
    [System.IO.Path]::GetFullPath((Join-Path $repositoryRoot $BuildDir))
}
$resolvedOutputDir = if ([System.IO.Path]::IsPathRooted($OutputDir)) {
    [System.IO.Path]::GetFullPath($OutputDir)
} else {
    [System.IO.Path]::GetFullPath((Join-Path $repositoryRoot $OutputDir))
}

if (-not (Test-Path -LiteralPath (Join-Path $resolvedBuildDir "CMakeCache.txt"))) {
    throw "CMake build directory not found: $resolvedBuildDir"
}

$cmake = Get-Command cmake -ErrorAction Stop
$cache = Get-Content -LiteralPath (Join-Path $resolvedBuildDir "CMakeCache.txt") -Raw
$qtDirMatch = [regex]::Match($cache, '(?m)^Qt6_DIR:PATH=(.+)$')
if (-not $qtDirMatch.Success) {
    throw "Qt6_DIR is missing from the CMake cache. Configure the build with Qt 6 first."
}
$qtDir = $qtDirMatch.Groups[1].Value.Trim().Replace("/", "\")

$buildTypeMatch = [regex]::Match($cache, '(?m)^CMAKE_BUILD_TYPE:STRING=(.*)$')
if ($buildTypeMatch.Success) {
    $buildType = $buildTypeMatch.Groups[1].Value.Trim()
    if ($buildType -and $buildType -ne "Release") {
        throw "The installer requires a Release build; current CMAKE_BUILD_TYPE is '$buildType'."
    }
}

$windeployqt = [System.IO.Path]::GetFullPath(
    (Join-Path $qtDir "..\..\..\bin\windeployqt.exe")
)
if (-not (Test-Path -LiteralPath $windeployqt)) {
    throw "windeployqt was not found at $windeployqt"
}
$qtBin = Split-Path -Parent $windeployqt
$compilerMatch = [regex]::Match($cache, '(?m)^CMAKE_CXX_COMPILER:[^=]*=(.+)$')
$compilerPath = if ($compilerMatch.Success) { $compilerMatch.Groups[1].Value.Trim() } else { "" }
$compilerDirectory = if ($compilerPath) { Split-Path -Parent $compilerPath } else { "" }
$isMinGW = $compilerPath -match '(?i)mingw|g\+\+'

$innoCompiler = Get-Command ISCC.exe -ErrorAction SilentlyContinue
if (-not $innoCompiler) {
    $innoCandidates = @(
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
        "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
    )
    $innoPath = $innoCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $innoPath) {
        throw "Inno Setup 6 was not found. Install it and ensure ISCC.exe is on PATH."
    }
    $innoCompilerPath = $innoPath
} else {
    $innoCompilerPath = $innoCompiler.Source
}

$projectText = Get-Content -LiteralPath (Join-Path $repositoryRoot "CMakeLists.txt") -Raw
$versionMatch = [regex]::Match(
    $projectText,
    'project\(\s*MaXXXPlayer\s+VERSION\s+([0-9]+(?:\.[0-9]+){1,2})'
)
if (-not $versionMatch.Success) {
    throw "Could not determine the MaXXXPlayer version from CMakeLists.txt."
}
$version = $versionMatch.Groups[1].Value

function Invoke-CheckedCommand {
    param(
        [Parameter(Mandatory = $true)][string]$Executable,
        [Parameter(Mandatory = $true)][string[]]$Arguments
    )

    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "'$Executable' failed with exit code $LASTEXITCODE."
    }
}

$originalPath = $env:Path
try {
    $env:Path = "$qtBin;$compilerDirectory;$originalPath"
    Invoke-CheckedCommand -Executable $cmake.Source -Arguments @(
        "--build", $resolvedBuildDir, "--config", "Release", "--target", "MaXXXPlayer"
    )
} finally {
    $env:Path = $originalPath
}

$executableCandidates = @(
    (Join-Path $resolvedBuildDir "MaXXXPlayer.exe"),
    (Join-Path $resolvedBuildDir "Release\MaXXXPlayer.exe")
)
$applicationExecutable = $executableCandidates |
    Where-Object { Test-Path -LiteralPath $_ } |
    Select-Object -First 1
if (-not $applicationExecutable) {
    throw "MaXXXPlayer.exe was not produced in $resolvedBuildDir."
}

$stageDir = Join-Path ([System.IO.Path]::GetTempPath()) "maxxxplayer-installer-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $stageDir | Out-Null

try {
    $stagedExecutable = Join-Path $stageDir "MaXXXPlayer.exe"
    Copy-Item -LiteralPath $applicationExecutable -Destination $stagedExecutable

    $deployArguments = @("--release", "--no-translations", "--dir", $stageDir)
    if ($isMinGW) {
        $deployArguments += "--compiler-runtime"
    }
    $deployArguments += $stagedExecutable
    $originalPath = $env:Path
    try {
        $env:Path = "$qtBin;$compilerDirectory;$originalPath"
        Invoke-CheckedCommand -Executable $windeployqt -Arguments $deployArguments
    } finally {
        $env:Path = $originalPath
    }

    New-Item -ItemType Directory -Path $resolvedOutputDir -Force | Out-Null
    $installerDefinition = Join-Path $repositoryRoot "installer\MaXXXPlayer.iss"
    $applicationIcon = Join-Path $repositoryRoot "resources\maxxxplayer.ico"
    Invoke-CheckedCommand -Executable $innoCompilerPath -Arguments @(
        "/DAppVersion=$version",
        "/DSourceDir=$stageDir",
        "/DOutputDir=$resolvedOutputDir",
        "/DAppIcon=$applicationIcon",
        $installerDefinition
    )

    $installerPath = Join-Path $resolvedOutputDir "MaXXXPlayer-Setup-$version.exe"
    if (-not (Test-Path -LiteralPath $installerPath)) {
        throw "Inno Setup completed without creating $installerPath."
    }
    Write-Host "Created installer: $installerPath"
} finally {
    Remove-Item -LiteralPath $stageDir -Recurse -Force
}
