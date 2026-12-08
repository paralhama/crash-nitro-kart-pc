@echo off
setlocal
cd /d "%~dp0"

set "GAMEDIR=%~dp0"
set "GAMEDIR=%GAMEDIR:~0,-1%"

if not exist "CrashNitroKart.exe" (
    echo.
    echo CrashNitroKart.exe was not found in this folder.
    echo Extract the whole ZIP before playing.
    echo.
    pause
    exit /b 1
)

rem Use the first disc image found in PUT_ISO_HERE.
set "ISO="
for %%E in (iso ISO bin BIN img IMG) do (
    for %%F in ("PUT_ISO_HERE\*.%%E") do (
        if not defined ISO if exist "%%~fF" set "ISO=%%~fF"
    )
)

if not defined ISO (
    echo.
    echo ======================================================================
    echo  No disc image found in PUT_ISO_HERE.
    echo.
    echo  Put YOUR Crash Nitro Kart PlayStation 2 ISO there
    echo  ^(SLUS-20649^) and run this file again.
    echo.
    echo  Formats: .iso  .bin  .img
    echo  Example: PUT_ISO_HERE\Crash Nitro Kart.iso
    echo ======================================================================
    echo.
    pause
    exit /b 1
)

echo Image : %ISO%
echo Saves : %GAMEDIR%\CrashNitroKart.ps2
echo.

rem 16-pixel screen tiles: four times fewer tile lists to build for the drawing
rem thread, the limit of the four-player split screen. The same pictures.
set "PS2_TILE=16"

"CrashNitroKart.exe" --disc "%ISO%" --window --game-dir "%GAMEDIR%" --memcard "%GAMEDIR%\CrashNitroKart.ps2"
set RC=%ERRORLEVEL%

if not "%RC%"=="0" (
    echo.
    echo The game exited with an error ^(code %RC%^).
    echo See README.txt, section "COMMON PROBLEMS".
    echo.
    pause
)

exit /b %RC%
