@echo off
setlocal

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

echo.
echo Copying header files...

for /r "%SOURCE%" %%F in (*.h *.hpp) do (
    set "FULL=%%F"
    call :COPY_HEADER "%%F"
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
set "RELATIVE=%FILE:*%SOURCE%\=%"
for %%D in ("%OUTPUT%\%RELATIVE%") do (
    if not exist "%%~dpD" mkdir "%%~dpD"
)
copy /Y "%FILE%" "%OUTPUT%\%RELATIVE%" >nul
echo Copied: %RELATIVE%
exit /b
