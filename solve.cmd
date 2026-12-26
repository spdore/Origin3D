@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /arch:AVX2 src\solve.cpp /Fowork\solve.obj /Febin\solve.exe || exit /b 1
bin\solve.exe
