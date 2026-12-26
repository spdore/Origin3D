@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\radiance_fit.cpp /Fowork\radiance_fit.obj /Febin\radiance_fit.exe  || exit /b 1
bin\radiance_fit.exe 448 6 || exit /b 1
copy /y work\radiance_keys.h src\radiance_keys.h >nul || exit /b 1
