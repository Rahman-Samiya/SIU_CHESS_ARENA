@echo off
REM ==========================================================================
REM  SIU CHESS ARENA - Windows build script
REM  Uses the TDM-GCC 4.9.2 compiler that ships with Dev-C++ (32-bit target).
REM  Usage:  build.bat            -> builds build\SIU_Chess_Arena.exe
REM          build.bat run        -> builds and runs the game
REM          build.bat tests      -> builds and runs the chess engine unit tests
REM  If Dev-C++ is installed elsewhere, edit DEVCPP_BIN below.
REM ==========================================================================
setlocal enabledelayedexpansion

set "DEVCPP_BIN=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin"
set "PATH=%DEVCPP_BIN%;%PATH%"
set "CXX=%DEVCPP_BIN%\g++.exe"
set "AR=%DEVCPP_BIN%\ar.exe"

if not exist "%CXX%" (
    echo [ERROR] g++ not found at "!CXX!".
    echo         Install Dev-C++ 5.11 or edit DEVCPP_BIN in build.bat
    exit /b 1
)

cd /d "%~dp0"
if not exist build\obj\bgi mkdir build\obj\bgi

if "%1"=="tests" goto tests

REM ---- 1. Build the bundled WinBGIm (graphics.h) library once ----------------
if exist build\libwinbgim.a goto game
echo [1/2] Building WinBGIm graphics library...
for %%f in (drawing misc mouse palette text winbgi winthread) do (
    "!CXX!" -m32 -O2 -w -c third_party\winbgim\%%f.cxx -o build\obj\bgi\%%f.o || goto fail
)
for %%f in (file dibutil) do (
    "!CXX!" -m32 -O2 -w -x c++ -c third_party\winbgim\%%f.c -o build\obj\bgi\%%f.o || goto fail
)
"%AR%" rcs build\libwinbgim.a build\obj\bgi\*.o || goto fail

:game
REM ---- 2. Build the game ----------------------------------------------------
echo [2/2] Compiling SIU Chess Arena...
set SRCS=
for /r src %%f in (*.cpp) do set SRCS=!SRCS! "%%f"
"%CXX%" -m32 -std=c++11 -O2 -Wall -DNOMINMAX -Isrc -Ithird_party\winbgim !SRCS! -o build\SIU_Chess_Arena.exe ^
    -static -static-libgcc -static-libstdc++ -Lbuild -lwinbgim ^
    -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -lwinmm -mwindows || goto fail

echo.
echo Build OK: build\SIU_Chess_Arena.exe
if "%1"=="run" start "" build\SIU_Chess_Arena.exe
exit /b 0

:tests
echo Building chess engine unit tests...
"%CXX%" -m32 -std=c++11 -O2 -Wall -Isrc tests\chess_tests.cpp src\chess\ChessBoard.cpp src\chess\ChessRulesEngine.cpp src\chess\ChessGameController.cpp ^
    -o build\chess_tests.exe -static-libgcc -static-libstdc++ || goto fail
build\chess_tests.exe
exit /b %errorlevel%

:fail
echo.
echo [BUILD FAILED]
exit /b 1
