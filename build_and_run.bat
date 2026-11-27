@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

echo ============================================================================
echo   DICH VA CHAY UNG DUNG QUAN LY PLAYLIST NHAC (C++ & RAYLIB 5.5)
echo ============================================================================
echo.

REM 1. Tim cong cu CMake (uu tien PATH, sau do tim trong Visual Studio 2022)
set "CMAKE_EXE="
where cmake >nul 2>nul
if %errorlevel%==0 (
    set "CMAKE_EXE=cmake"
) else (
    for %%P in (
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        "C:\Program Files\CMake\bin\cmake.exe"
    ) do (
        if exist %%P (
            set "CMAKE_EXE=%%~P"
            goto :found_cmake
        )
    )
)

:found_cmake
if "%CMAKE_EXE%"=="" (
    echo [LOI] Khong tim thay CMake tren may!
    echo Vui long cai dat CMake hoac Visual Studio Build Tools 2022.
    pause
    exit /b 1
)

echo [1/3] Dang cau hinh CMake (lan dau se tu dong tai Raylib 5.5)...
"%CMAKE_EXE%" -B build -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo [LOI] Cau hinh CMake that bai! Hay kiem tra ket noi mang hoac Visual Studio.
    pause
    exit /b 1
)

echo.
echo [2/3] Dang bien dich du an o che do Release...
"%CMAKE_EXE%" --build build --config Release
if %errorlevel% neq 0 (
    echo [LOI] Bien dich that bai!
    pause
    exit /b 1
)

echo.
echo [3/3] Dang chay Unit Test kiem tra Danh sach lien ket doi vong...
"%~dp0build\Release\PlaylistTests.exe"
if %errorlevel% neq 0 (
    echo [CANH BAO] Mot so test that bai!
    pause
    exit /b 1
)

echo.
echo Dang khoi dong ung dung PlaylistApp.exe...
start "" "%~dp0build\Release\PlaylistApp.exe"
exit /b 0
