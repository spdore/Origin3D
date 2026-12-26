@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\survey.cpp /Fowork\survey.obj /Febin\survey.exe || exit /b 1
bin\survey.exe
