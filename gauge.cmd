@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\gauge.cpp /Fowork\gauge.obj /Febin\gauge.exe  || exit /b 1

