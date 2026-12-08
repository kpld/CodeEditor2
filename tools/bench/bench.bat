@echo off
rem Build ts_bench.exe by linking against the objects already produced by the
rem main build (avoids recompiling the huge grammar files).
setlocal
cd /d "%~dp0"

set VSDIR=C:\VS2022
set VCVER=14.44.35207
set SDKROOT=C:\Program Files (x86)\Windows Kits\10
set SDKVER=10.0.26100.0
set ROOT=%~dp0..\..
set BUILD=%ROOT%\build\CMakeFiles\CodeEditor2.dir\third_party

set "PATH=%VSDIR%\VC\Tools\MSVC\%VCVER%\bin\Hostx64\x64;%PATH%"
set "INCLUDE=%VSDIR%\VC\Tools\MSVC\%VCVER%\include;%SDKROOT%\Include\%SDKVER%\ucrt;%SDKROOT%\Include\%SDKVER%\um;%SDKROOT%\Include\%SDKVER%\shared"
set "LIB=%VSDIR%\VC\Tools\MSVC\%VCVER%\lib\x64;%SDKROOT%\Lib\%SDKVER%\ucrt\x64;%SDKROOT%\Lib\%SDKVER%\um\x64"

cl /nologo /O2 /std:c11 /utf-8 /MD ts_bench.c ^
  "%BUILD%\tree-sitter\lib\src\lib.c.obj" ^
  /I"%ROOT%\third_party\tree-sitter\lib\include" ^
  /Fe:ts_bench.exe
if errorlevel 1 exit /b 1
echo built ts_bench.exe
endlocal
