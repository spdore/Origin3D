@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\sensor_fit.cpp /Fowork\sensor_fit.obj /Febin\sensor_fit.exe  || exit /b 1
bin\sensor_fit.exe || exit /b 1
copy /y work\sensor_keys.h src\sensor_keys.h >nul || exit /b 1
