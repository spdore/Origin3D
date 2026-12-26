@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\illumination.cpp /Fowork\illumination.obj /Febin\illumination.exe || exit /b 1
bin\illumination.exe 384 4 || exit /b 1
copy /y work\response_keys.h src\response_keys.h >nul || exit /b 1
