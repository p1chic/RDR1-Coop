@echo off
rem Sin argumentos: todo. Con uno (hook, steam, anf, unidad): solo esa pieza; asi se compilan a la vez.
setlocal
cd /d "%~dp0"
if not exist tmp mkdir tmp
if "%1"=="" (
  powershell -NoProfile -ExecutionPolicy Bypass -File piezas.ps1 || exit /b 1
  powershell -NoProfile -ExecutionPolicy Bypass -File escenarios.ps1
  exit /b
)
call "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
set "O=/nologo /std:c++17 /utf-8 /EHsc /MT /D_CRT_SECURE_NO_WARNINGS"
if not exist tmp\%1 mkdir tmp\%1
goto %1
:hook
ml64 /nologo /c /Fotmp\hook\asm.obj hook_falso.asm >nul || exit /b 1
cl %O% /LD /Fotmp\hook\ hook_falso.cpp tmp\hook\asm.obj /Fe:tmp\ScriptHookRDR.dll /link /IMPLIB:tmp\h.lib "/EXPORT:?drawRect@@YAXMMMMHHHHM@Z=RectAsm" || exit /b 1
exit /b 0
:steam
cl %O% /LD /Fotmp\steam\ steam_falso.cpp /Fe:tmp\steam_api64.dll /link /IMPLIB:tmp\s.lib || exit /b 1
exit /b 0
:mando
cl %O% /LD /Fotmp\mando\ mando_falso.cpp /Fe:tmp\xinput1_4.dll /link /IMPLIB:tmp\x.lib || exit /b 1
exit /b 0
:anf
cl %O% /Fotmp\anf\ anfitrion.cpp /Fe:tmp\anfitrion.exe || exit /b 1
exit /b 0
:unidad
cl %O% /Fotmp\unidad\ unidad.cpp /Fe:tmp\unidad.exe /link ws2_32.lib user32.lib || exit /b 1
tmp\unidad.exe || exit /b 1
exit /b 0
