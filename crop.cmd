@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\crop.cpp /Fowork\crop.obj /Febin\crop.exe || exit /b 1
