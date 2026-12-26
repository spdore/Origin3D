@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /LD /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\stage.cpp /Fowork\stage.obj /Febin\OriginBridge.dll /link /implib:work\stage.lib /opt:ref || exit /b 1
