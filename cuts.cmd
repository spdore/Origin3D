@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\cuts.cpp /Fowork\cuts.obj /Febin\cuts.exe || exit /b 1
bin\cuts.exe

