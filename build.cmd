@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\main.cpp /Fowork\main.obj /Febin\render.exe || exit /b 1
