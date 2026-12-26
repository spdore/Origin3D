@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /arch:AVX2 /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\refit.cpp /Fowork\refit.obj /Febin\refit.exe || exit /b 1
