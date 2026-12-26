@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\pulse.cpp /Fowork\pulse.obj /Febin\pulse.exe || exit /b 1
bin\pulse.exe 384 || exit /b 1
copy /y work\pulse_keys.h src\pulse_keys.h >nul
