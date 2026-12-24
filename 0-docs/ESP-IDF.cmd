@echo off
cd /d "%~dp0"
pwsh.exe -NoLogo -NoExit -File "%~dp00-docs\system-requierment\activate.ps1"
