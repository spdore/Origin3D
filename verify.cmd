@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\verify.cpp /Fowork\verify.obj /Febin\verify.exe || exit /b 1

