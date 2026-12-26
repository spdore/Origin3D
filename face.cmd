@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\face_fit.cpp /Fowork\face_fit.obj /Febin\face_fit.exe  || exit /b 1
bin\face_fit.exe || exit /b 1
copy /y work\face_keys.h src\face_keys.h >nul
