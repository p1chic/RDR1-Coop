@echo off
setlocal
cd /d "%~dp0"
set "JUEGO=D:\Juegos\Steam\steamapps\common\Red Dead Redemption"
if not "%~1"=="" set "JUEGO=%~1"
if not exist "%JUEGO%\RDR.exe" (echo No encuentro RDR.exe en "%JUEGO%".& goto mal)
"%SystemRoot%\System32\tasklist.exe" /fi "imagename eq RDR.exe" 2>nul | "%SystemRoot%\System32\find.exe" /i "RDR.exe" >nul && (echo Cierra el juego primero.& goto mal)
if not exist salida\RDR1Coop.asi (echo Falta salida\RDR1Coop.asi: ejecuta compilar.bat.& goto mal)
for %%F in (ScriptHookRDR.dll dinput8.dll) do if not exist "%JUEGO%\%%F" if not exist "scripthook\%%F" (echo Falta scripthook\%%F: es de ScriptHookRDR.& goto mal)
rem Solo se copia lo que no este ya; se marca lo nuestro para poder quitarlo.
for %%F in (ScriptHookRDR.dll dinput8.dll) do if not exist "%JUEGO%\%%F" (
  copy /y "scripthook\%%F" "%JUEGO%\%%F" >nul || goto mal
  echo rdr1coop> "%JUEGO%\%%F.rdr1coop"
  echo Instalado %%F
)
copy /y salida\RDR1Coop.asi "%JUEGO%\RDR1Coop.asi" >nul || goto mal
if not exist "%JUEGO%\RDR1Coop.ini" copy RDR1Coop.ini "%JUEGO%\RDR1Coop.ini" >nul || goto mal
echo Instalado RDR1Coop.asi (el .ini que ya hubiera se respeta)
if "%~1"=="" pause
exit /b 0
:mal
if "%~1"=="" pause
exit /b 1
