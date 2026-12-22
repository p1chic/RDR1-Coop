@echo off
setlocal
cd /d "%~dp0"
call "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (echo No encuentro Visual Studio.& exit /b 1)
if not exist obj mkdir obj
if not exist salida mkdir salida
set "CARAS="
if exist arte\caras.png (
  echo 1 RCDATA "arte\\caras.png"> obj\caras.rc
  rc /nologo /i . /fo obj\caras.res obj\caras.rc || exit /b 1
  set "CARAS=obj\caras.res"
)
cl /nologo /LD /O2 /Zi /Fdobj\ /EHsc /MT /std:c++17 /W4 /utf-8 /Foobj\ src\rdr1coop.cpp /Fe:salida\RDR1Coop.asi /link /DEBUG /OPT:REF /OPT:ICF /PDB:salida\RDR1Coop.pdb /PDBALTPATH:RDR1Coop.pdb %CARAS% ws2_32.lib user32.lib /IMPLIB:obj\RDR1Coop.lib
if errorlevel 1 (echo FALLO DE COMPILACION& exit /b 1)
echo Hecho: salida\RDR1Coop.asi
