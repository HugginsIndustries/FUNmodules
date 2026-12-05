@echo off
setlocal
if "%MSYS2_DIR%"=="" set "MSYS2_DIR=C:\msys64"

set "MSYSTEM=MINGW64"
set "CHERE_INVOKING=1"
set "PATH=%MSYS2_DIR%\mingw64\bin;%MSYS2_DIR%\usr\bin;%PATH%"

set "BASH=%MSYS2_DIR%\usr\bin\bash.exe"

rem Build and run the headless core tests through the same make target as Linux and CI
"%BASH%" -lc "make core_tests"
endlocal
