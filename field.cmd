@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\field_fit.cpp /Fowork\field_fit.obj /Febin\field_fit.exe  || exit /b 1
if "%~1"=="build" exit /b 0
bin\field_fit.exe 576 5 || exit /b 1
copy /y work\field_keys.h src\field_keys.h >nul || exit /b 1
