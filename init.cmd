@echo off
cd /d "%~dp0"
if defined ORIGIN3D_ENV goto ready
if defined VSCMD_VER goto flags
set "ORIGIN3D_VC="
for %%R in ("%ProgramFiles%" "%ProgramFiles(x86)%") do for %%V in (2022 2019) do for %%E in (Community Professional Enterprise BuildTools) do if not defined ORIGIN3D_VC if exist "%%~R\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" set "ORIGIN3D_VC=%%~R\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
if not defined ORIGIN3D_VC (
    echo Open the x64 Native Tools Command Prompt with MSVC and Windows SDK.
    exit /b 1
)
call "%ORIGIN3D_VC%" >nul
if errorlevel 1 exit /b 1
:flags
set "FLAGS=/nologo /O2 /EHsc /std:c++17 /utf-8 /W3 /MT /DUNICODE /D_UNICODE /DNOMINMAX"
set "ORIGIN3D_ENV=1"
:ready
cd /d "%~dp0"
if not exist bin mkdir bin
if not exist work mkdir work
if not exist reports mkdir reports
if not exist delivery mkdir delivery
exit /b 0

