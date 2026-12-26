@echo off
call "%~dp0init.cmd" || exit /b 1
cl %FLAGS% /wd4244 /wd4305 /wd4838 /wd4267 /wd4018 src\hitboxes.cpp /Fowork\hitboxes.obj /Febin\hitboxes.exe || exit /b 1
if /i not "%~1"=="check" exit /b 0
setlocal
set "failed=0"
bin\hitboxes.exe reports\r08-actors 3249 3502 1 --verify --strict --boxes || set "failed=1"
for %%M in (self buildings street) do (
    bin\hitboxes.exe reports\r08-%%M 3249 3502 1 --verify --strict || set "failed=1"
)
exit /b %failed%
