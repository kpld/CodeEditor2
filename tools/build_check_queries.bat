@echo off
rem ===========================================================================
rem  Build tools/check_queries.c (standalone grammar/query self-check).
rem  Keeps the same manual MSVC environment as build.bat.
rem  NOTE: keep this file ASCII-only (cmd.exe reads .bat using the OEM code page).
rem ===========================================================================
setlocal
cd /d "%~dp0.."

set VSDIR=C:\VS2022
set VCVER=14.44.35207
set SDKROOT=C:\Program Files (x86)\Windows Kits\10
set SDKVER=10.0.26100.0

set "PATH=%VSDIR%\VC\Tools\MSVC\%VCVER%\bin\Hostx64\x64;%SDKROOT%\bin\%SDKVER%\x64;%PATH%"
set "INCLUDE=%VSDIR%\VC\Tools\MSVC\%VCVER%\include;%SDKROOT%\Include\%SDKVER%\ucrt;%SDKROOT%\Include\%SDKVER%\um;%SDKROOT%\Include\%SDKVER%\shared"
set "LIB=%VSDIR%\VC\Tools\MSVC\%VCVER%\lib\x64;%SDKROOT%\Lib\%SDKVER%\ucrt\x64;%SDKROOT%\Lib\%SDKVER%\um\x64"

if not exist build\bin mkdir build\bin

cl /nologo /std:c11 /utf-8 /O2 /D_CRT_SECURE_NO_WARNINGS ^
   /I third_party\tree-sitter\lib\include /I third_party\tree-sitter\lib\src ^
   tools\check_queries.c third_party\tree-sitter\lib\src\lib.c ^
   /Fe:build\bin\check_queries.exe
if errorlevel 1 (
    echo [ERROR] check_queries build failed.
    exit /b 1
)
echo   Done: %CD%\build\bin\check_queries.exe
endlocal
