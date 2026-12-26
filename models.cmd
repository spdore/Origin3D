@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\models.cpp /Fowork\models.obj /Febin\models.exe || exit /b 1
bin\models.exe

