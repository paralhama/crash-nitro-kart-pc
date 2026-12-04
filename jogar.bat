@echo off
setlocal
cd /d "%~dp0"

set "GAMEDIR=%~dp0"
set "GAMEDIR=%GAMEDIR:~0,-1%"

if not exist "CrashNitroKart.exe" (
    echo.
    echo CrashNitroKart.exe nao foi encontrado nesta pasta.
    echo Extraia o ZIP inteiro antes de jogar.
    echo.
    pause
    exit /b 1
)

rem Pega a primeira imagem de disco que estiver em PUT_ISO_HERE.
set "ISO="
for %%E in (iso ISO bin BIN img IMG) do (
    for %%F in ("PUT_ISO_HERE\*.%%E") do (
        if not defined ISO if exist "%%~fF" set "ISO=%%~fF"
    )
)

if not defined ISO (
    echo.
    echo ======================================================================
    echo  Nenhuma imagem de disco encontrada em PUT_ISO_HERE.
    echo.
    echo  Coloque ali a ISO do SEU Crash Nitro Kart de PlayStation 2
    echo  ^(SLUS-206.49^) e abra este arquivo de novo.
    echo.
    echo  Formatos: .iso  .bin  .img
    echo  Exemplo : PUT_ISO_HERE\Crash Nitro Kart.iso
    echo ======================================================================
    echo.
    pause
    exit /b 1
)

echo Imagem : %ISO%
echo Saves  : %GAMEDIR%\CrashNitroKart.ps2
echo.

"CrashNitroKart.exe" --disc "%ISO%" --window --game-dir "%GAMEDIR%" --memcard "%GAMEDIR%\CrashNitroKart.ps2"
set RC=%ERRORLEVEL%

if not "%RC%"=="0" (
    echo.
    echo O jogo terminou com erro ^(codigo %RC%^).
    echo Veja o LEIA-ME.txt, secao "PROBLEMAS COMUNS".
    echo.
    pause
)

exit /b %RC%
