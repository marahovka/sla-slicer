@echo off
set PATH=C:\Qt\Qt5.12.12\5.12.12\mingw73_64\bin;C:\Qt\Qt5.12.12\Tools\mingw730_64\bin;%PATH%
cd /d "%~dp0build\apps\Backend"
start "" /B Backend.exe
timeout /t 2 /nobreak >nul
start http://localhost:8080
exit