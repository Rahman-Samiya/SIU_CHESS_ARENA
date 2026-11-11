@echo off
rem ==========================================================================
rem  build_tests.bat - builds and runs the SIU Chess Arena chess engine tests
rem  Compiler: Dev-C++ bundled TDM-GCC 4.9.2 (32-bit, C++11)
rem ==========================================================================
setlocal
cd /d "%~dp0"

set "GXX_DIR=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin"
set "GXX=%GXX_DIR%\g++.exe"
if not exist "%GXX%" (
    echo ERROR: compiler not found at "%GXX%"
    exit /b 2
)
set "PATH=%GXX_DIR%;%PATH%"

if not exist build mkdir build

echo Building build\chess_tests.exe ...
"%GXX%" -m32 -std=c++11 -O2 -Wall -Wextra -Isrc tests\chess_tests.cpp src\chess\ChessBoard.cpp src\chess\ChessRulesEngine.cpp src\chess\ChessGameController.cpp -o build\chess_tests.exe -static-libgcc -static-libstdc++
if errorlevel 1 (
    echo BUILD FAILED
    exit /b 1
)

echo Running tests ...
build\chess_tests.exe
set "RESULT=%ERRORLEVEL%"
if not "%RESULT%"=="0" (
    echo TESTS FAILED
) else (
    echo ALL TESTS PASSED
)
exit /b %RESULT%
