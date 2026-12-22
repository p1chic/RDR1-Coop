@echo off
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File herramientas\publicar.ps1
pause
