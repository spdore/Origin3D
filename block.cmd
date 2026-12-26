@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\block_fit.cpp /Fowork\block_fit.obj /Febin\block_fit.exe  || exit /b 1
bin\block_fit.exe > reports\block.txt || exit /b 1
copy /y work\block_keys.h src\block_keys.h >nul || exit /b 1
