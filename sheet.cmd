@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\sheet.cpp /Fowork\sheet.obj /Febin\sheet.exe || exit /b 1
