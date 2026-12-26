@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% src\review.cpp /Fowork\review.obj /Febin\review.exe || exit /b 1
