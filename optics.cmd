@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\optics_fit.cpp /Fowork\optics.obj /Febin\optics.exe || exit /b 1
bin\optics.exe || exit /b 1
copy /y work\optical_keys.h src\optical_keys.h >nul || exit /b 1
