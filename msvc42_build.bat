@echo off
setlocal
if /I "%~1"=="--locked" goto :build
powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "%~dp0scripts\msvc42_build.ps1" -Source "%~1"
exit /b %ERRORLEVEL%

:build
shift
if not defined ATG_MATCHING_OBJECT_DIR exit /b 1
pushd "%~dp0" || exit /b 1

:: Compile original game objects for objdiff using MSVC 4.2.
:: Only direct src/game files are in scope; host-specific subdirectories are not.
::
:: Usage: msvc42_build.bat [source]
::   msvc42_build.bat              compile every direct src\game\*.c and *.cpp
::   msvc42_build.bat script.c     compile that file (path, or name under src\game)
set "TOOLCHAIN=%CD%\msvc42_toolchain"
set "PATH=%TOOLCHAIN%\bin;%PATH%"
set "INCLUDE=%TOOLCHAIN%\include;%INCLUDE%"
set "LIB=%TOOLCHAIN%\lib;%LIB%"
if not exist "%TOOLCHAIN%\bin\cl.exe" (
    echo ERROR: MSVC 4.2 compiler not found in msvc42_toolchain.
    popd
    exit /b 1
)
if not exist "build\game" mkdir "build\game"
if not exist "build\game" (
    popd
    exit /b 1
)

set "CL_TEMP=%TEMP%\atg1-cl-%RANDOM%-%RANDOM%.log"
set "BUILD_FAILED=0"
set "BUILD_COUNT=0"
if "%~1"=="" (
    for %%S in ("src\game\*.c" "src\game\*.cpp") do call :compile "%%~S"
) else (
    call :compile_arg "%~1"
    if errorlevel 1 (
        popd
        exit /b 1
    )
)
if exist "%CL_TEMP%" del /q "%CL_TEMP%"
if "%BUILD_FAILED%"=="1" (
    powershell -NoProfile -NonInteractive -Command "Write-Host 'ERROR: One or more objects failed to compile.' -ForegroundColor Red"
    popd
    exit /b 1
)
echo SUCCESS: Built %BUILD_COUNT% objects in build\game for objdiff.
popd
exit /b 0

:compile_arg
if exist "%~1" (
    call :compile "%~1"
    exit /b 0
)
if exist "src\game\%~1" (
    call :compile "src\game\%~1"
    exit /b 0
)
echo ERROR: Source not found: %~1
echo Pass a source path, or a file name under src\game.
exit /b 1

:compile
"%TOOLCHAIN%\bin\cl.exe" /nologo /c /O2 /Oi /G5 /GX /Fo"%ATG_MATCHING_OBJECT_DIR%\%~n1.obj" "%~1" > "%CL_TEMP%" 2>&1
set "CL_ERR=%ERRORLEVEL%"
powershell -NoProfile -NonInteractive -Command "Get-Content -LiteralPath $env:CL_TEMP | ForEach-Object { if ($_ -match 'error') { Write-Host $_ -ForegroundColor Red } elseif ($_ -match 'warning') { Write-Host $_ -ForegroundColor Yellow } else { Write-Host $_ } }"
if not "%CL_ERR%"=="0" (
    if exist "%ATG_MATCHING_OBJECT_DIR%\%~n1.obj" del /q "%ATG_MATCHING_OBJECT_DIR%\%~n1.obj"
    echo ERROR: Compilation failed for %~1
    set "BUILD_FAILED=1"
) else (
    set /a BUILD_COUNT+=1 >nul
)
exit /b 0
