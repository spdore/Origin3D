@echo off
call "%~dp0init.cmd" || exit /b 1
call "%~dp0binary.cmd" || exit /b 1
cl %FLAGS% /DEMBED_SHADERS /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\player.cpp /Fowork\player.obj /Febin\Origin3D.exe /link /subsystem:windows /opt:ref /opt:icf || exit /b 1
if exist work\audio.pcm copy /y work\audio.pcm bin\sound.pcm >nul
bin\binary.exe bin\Origin3D.exe || exit /b 1
dumpbin /nologo /imports bin\Origin3D.exe >reports\imports.txt || exit /b 1
exit /b 0
