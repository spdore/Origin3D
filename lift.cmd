@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\lift_fit.cpp /Fowork\lift_fit.obj /Febin\lift_fit.exe  || exit /b 1
bin\lift_fit.exe > reports\lift.txt || exit /b 1
copy /y work\lift_keys.h src\lift_keys.h >nul || exit /b 1
