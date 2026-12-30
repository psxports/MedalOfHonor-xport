@echo off
setlocal
pushd "%~dp0..\..\..\bin" || exit /b 1
set "MOH_LAN=host"
set "MOH_MAP=%~1"
set "MOH_RULE=%~2"
echo Hosting as P1. Waiting up to two minutes for P2...
MOH.exe
set "result=%errorlevel%"
popd
exit /b %result%
