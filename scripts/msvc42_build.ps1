param([string]$Source = '')

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$lockDirectory = Join-Path $projectRoot 'out'
[System.IO.Directory]::CreateDirectory($lockDirectory) | Out-Null
$lockPath = Join-Path $lockDirectory 'msvc42-build.lock'
try {
    $buildLock = [System.IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None')
} catch [System.IO.IOException] {
    Write-Host 'ERROR: Another MSVC matching-object build is running in this project. Wait for it to finish and retry.'
    exit 1
}

$stageDirectory = Join-Path $lockDirectory ('msvc42-stage-' + [Guid]::NewGuid().ToString('N'))
[System.IO.Directory]::CreateDirectory($stageDirectory) | Out-Null
$env:ATG_MATCHING_OBJECT_DIR = $stageDirectory
try {
    & (Join-Path $projectRoot 'msvc42_build.bat') --locked $Source
    $buildExitCode = $LASTEXITCODE
    $objectDirectory = Join-Path $projectRoot 'build\game'
    [System.IO.Directory]::CreateDirectory($objectDirectory) | Out-Null
    foreach ($object in Get-ChildItem -LiteralPath $stageDirectory -Filter '*.obj') {
        $destination = Join-Path $objectDirectory $object.Name
        $published = $false
        for ($attempt = 0; $attempt -lt 10; $attempt++) {
            try {
                [System.IO.File]::Copy($object.FullName, $destination, $true)
                $published = $true
                break
            } catch [System.IO.IOException] {
                $publishError = $_.Exception.Message
                Start-Sleep -Milliseconds 100
            }
        }
        if (-not $published) {
            Write-Host "ERROR: Cannot publish ${destination}: $publishError"
            $buildExitCode = 1
        }
    }
} finally {
    $resolvedStage = [System.IO.Path]::GetFullPath($stageDirectory)
    $resolvedOutput = [System.IO.Path]::GetFullPath($lockDirectory) + [System.IO.Path]::DirectorySeparatorChar
    if (-not $resolvedStage.StartsWith($resolvedOutput, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw 'Refusing to clean a staging directory outside the project output directory.'
    }
    Remove-Item -LiteralPath $resolvedStage -Recurse -Force
    $buildLock.Dispose()
}
exit $buildExitCode
