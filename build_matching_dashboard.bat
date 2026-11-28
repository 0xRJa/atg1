@echo off
setlocal
pushd "%~dp0" || exit /b 1

set "DASHBOARD_BUILD_FAILED=0"
set "DASHBOARD_REPORT_FLAGS="
if /I "%~1"=="--report-only" goto :report
call "%~dp0msvc42_build.bat"
if not errorlevel 1 goto :report
set "DASHBOARD_BUILD_FAILED=1"
set "DASHBOARD_REPORT_FLAGS=--build-failed"
echo WARNING: Object build failed. Refreshing the dashboard from available objects.

:report
py -3 scripts\matching_report.py --strict --output "%CD%\matching" %DASHBOARD_REPORT_FLAGS%
if errorlevel 1 goto :failed

echo.
echo Dashboard: %CD%\matching\index.html
if "%DASHBOARD_BUILD_FAILED%"=="1" goto :failed
popd
exit /b 0

:failed
echo ERROR: Build or report generation failed. Check the output and dashboard warnings above.
popd
exit /b 1
