@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\wrist.cpp /Fowork\wrist.obj /Febin\wrist.exe  || exit /b 1

