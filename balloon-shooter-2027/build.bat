@echo off
rem Builds BalloonShooter.exe with MinGW. Close the game first, then double-click this file.
setlocal
cd /d "%~dp0"
set "PATH=C:\MinGW\bin;%PATH%"
windres icon.rc icon.o && g++ -std=gnu++14 -D_WIN32_WINNT=0x0601 -O2 -Wno-write-strings iMain.cpp game.cpp icon.o -o BalloonShooter.exe -static -mwindows -lglut32 -lglu32 -lopengl32 -lwinmm -lgdi32
if errorlevel 1 (echo Build failed. Is the game still open?) else (echo Done: BalloonShooter.exe)
del icon.o 2>nul
if not "%1"=="nopause" pause
