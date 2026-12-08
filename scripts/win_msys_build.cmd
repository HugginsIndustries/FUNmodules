@echo off
setlocal
rem Builds the plugin from a Command Prompt in the repo's root. The Rack SDK comes from .env or
rem RACK_SDK through scripts/msys2_env.sh, which stops with an error when neither sets one.

rem --- Configure MSYS2 location (override by setting MSYS2_DIR) ---
if "%MSYS2_DIR%"=="" set "MSYS2_DIR=C:\msys64"

set "MSYSTEM=MINGW64"
set "CHERE_INVOKING=1"
set "PATH=%MSYS2_DIR%\mingw64\bin;%MSYS2_DIR%\usr\bin;%PATH%"

set "BASH=%MSYS2_DIR%\usr\bin\bash.exe"

rem Build via MSYS2 bash
"%BASH%" -lc "source scripts/msys2_env.sh && make -j$(nproc)"
endlocal
