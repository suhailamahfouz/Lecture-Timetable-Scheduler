@echo off
title Lecture Timetable Scheduler
color 0A

echo.
echo  =====================================================
echo    LECTURE TIMETABLE SCHEDULER
echo    Sohaila ^| Radwa ^| Amany ^| Yusuf
echo  =====================================================
echo.

:: ── Step 1: Check g++ ─────────────────────────────────
echo  [1/3] Checking compiler...
where g++ >nul 2>&1
if %errorlevel% neq 0 (
    color 0C
    echo.
    echo  [ERROR] g++ not found!
    echo  Please install MinGW and add it to PATH.
    echo  Download: https://www.mingw-w64.org/
    echo.
    pause
    exit /b 1
)
echo  [OK] g++ found.

:: ── Step 2: Compile C++ ───────────────────────────────
echo.
echo  [2/3] Compiling timetable.cpp...
g++ -std=c++17 -O2 -o timetable.exe timetable.cpp

if %errorlevel% neq 0 (
    color 0C
    echo.
    echo  [ERROR] Compilation failed!
    echo  Check timetable.cpp for errors.
    echo.
    pause
    exit /b 1
)
echo  [OK] Compiled successfully ^> timetable.exe

:: ── Step 3: Check Python ──────────────────────────────
echo.
echo  [3/3] Starting server...
where python >nul 2>&1
if %errorlevel% neq 0 (
    where python3 >nul 2>&1
    if %errorlevel% neq 0 (
        color 0C
        echo.
        echo  [ERROR] Python not found!
        echo  Please install Python 3 from https://python.org
        echo.
        pause
        exit /b 1
    )
    set PYTHON=python3
) else (
    set PYTHON=python
)
echo  [OK] Python found ^(%PYTHON%^).

:: ── Step 4: Open browser after short delay ────────────
echo.
echo  Opening browser in 2 seconds...
timeout /t 2 /nobreak >nul
start "" "http://localhost:8000/index.html"

:: ── Step 5: Start server (blocking — keep window open) 
echo.
echo  =====================================================
echo   Server running at http://localhost:8000
echo   Close this window to stop the server.
echo  =====================================================
echo.
%PYTHON% server.py

:: If server exits
echo.
echo  Server stopped.
pause
