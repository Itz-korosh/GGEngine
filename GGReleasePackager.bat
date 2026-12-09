@echo off
setlocal enabledelayedexpansion

echo =====================================
echo       GGEngine Release Packager
echo =====================================

set "SOURCE=src"
set "OUTPUT=bin\include"

if not exist "%SOURCE%" (
    echo ERROR: src folder not found!
    pause
    exit /b 1
)

if not exist "%OUTPUT%" mkdir "%OUTPUT%"

rem --- Resolve absolute paths so stripping is exact ---
pushd "%SOURCE%"
set "SOURCE_ABS=%CD%"
popd
pushd "%OUTPUT%"
set "OUTPUT_ABS=%CD%"
popd

echo Source : %SOURCE_ABS%
echo Output : %OUTPUT_ABS%
echo.
echo Copying header files...

for %%E in (h hpp) do (
    for /r "%SOURCE_ABS%" %%F in (*.%%E) do call :COPY_HEADER "%%F"
)

echo.
echo =====================================
echo Headers copied successfully!
echo Output: %OUTPUT%
echo =====================================

pause
exit /b 0

:COPY_HEADER
set "FILE=%~1"

rem --- Strip the absolute source root + trailing backslash ---
set "RELATIVE=!FILE:%SOURCE_ABS%\=!"

rem --- If stripping failed, skip (file outside source) ---
if "!RELATIVE!"=="!FILE!" (
    echo SKIP ^(outside source^): !FILE!
    exit /b
)

rem --- Safety: reject any path that still looks absolute ---
echo !RELATIVE! | find ":" >nul
if not errorlevel 1 (
    echo SKIP ^(unexpected absolute relative^): !RELATIVE!
    exit /b
)

set "DEST=%OUTPUT_ABS%\!RELATIVE!"

for %%D in ("!DEST!") do (
    if not exist "%%~dpD" mkdir "%%~dpD" 2>nul
)

copy /Y "!FILE!" "!DEST!" >nul
if errorlevel 1 (
    echo FAILED: !RELATIVE!
) else (
    echo Copied: !RELATIVE!
)
exit /b