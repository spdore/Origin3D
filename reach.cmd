@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\reach_fit.cpp /Fowork\reach_fit.obj /Febin\reach_fit.exe  || exit /b 1
bin\reach_fit.exe || exit /b 1
copy /y work\reach_keys.h src\reach_keys.h >nul
