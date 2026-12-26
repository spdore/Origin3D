@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4005 /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\continuity.cpp /Fowork\continuity.obj /Febin\continuity.exe || exit /b 1
