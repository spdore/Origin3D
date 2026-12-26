@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\gaze_fit.cpp /Fowork\gaze_fit.obj /Febin\gaze_fit.exe  || exit /b 1
bin\gaze_fit.exe %* || exit /b 1
copy /y work\gaze_keys.h src\gaze_keys.h >nul
