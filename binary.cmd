@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\binary.cpp /Fowork\binary.obj /Febin\binary.exe || exit /b 1
bin\binary.exe || exit /b 1
