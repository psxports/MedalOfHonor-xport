@echo off
setlocal
pushd "%~dp0..\..\..\bin" || exit /b 1
set "MOH_LAN=join"
if not "%~1"=="" set "MOH_LAN=%~1"
echo Joining as P2. Looking for the LAN host...
MOH.exe
set "result=%errorlevel%"
popd
exit /b %result%
