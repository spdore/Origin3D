@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\extract.cpp /Fowork\extract.obj /Febin\extract.exe || exit /b 1
bin\extract.exe >reports\extract.txt
if errorlevel 1 exit /b 1
type reports\extract.txt
