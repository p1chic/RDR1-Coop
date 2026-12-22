@echo off
setlocal
cd /d "%~dp0"
set "JUEGO=D:\Juegos\Steam\steamapps\common\Red Dead Redemption"
if not "%~1"=="" set "JUEGO=%~1"
if not exist "%JUEGO%\RDR.exe" (echo No encuentro RDR.exe en "%JUEGO%".& goto mal)
"%SystemRoot%\System32\tasklist.exe" /fi "imagename eq RDR.exe" 2>nul | "%SystemRoot%\System32\find.exe" /i "RDR.exe" >nul && (echo Cierra el juego primero.& goto mal)
if exist "%JUEGO%\RDR1Coop.asi" (del "%JUEGO%\RDR1Coop.asi" || goto mal)
for %%F in (RDR1Coop.anterior RDR1Coop.nueva) do if exist "%JUEGO%\%%F" del "%JUEGO%\%%F"
for %%F in (ScriptHookRDR.dll dinput8.dll) do if exist "%JUEGO%\%%F.rdr1coop" (
  if exist "%JUEGO%\%%F" del "%JUEGO%\%%F"
  del "%JUEGO%\%%F.rdr1coop"
)
echo Quitado. RDR1Coop.log y RDR1Coop.ini se conservan.
if "%~1"=="" pause
exit /b 0
:mal
if "%~1"=="" pause
exit /b 1
