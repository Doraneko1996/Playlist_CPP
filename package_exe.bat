@echo off
setlocal enabledelayedexpansion
chcp 65001 >nul

echo ============================================================================
echo   DONG GOI PLAYLIST STUDIO THANH 1 FILE .EXE DOC LAP (FONT + 6 BAI MP3)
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
    if /i not "%~1"=="--no-pause" pause
    exit /b 1
)

set "RAYLIB_CACHE_ARG="
if exist "%~dp0build\_deps\raylib-src\CMakeLists.txt" (
    set "RAYLIB_CACHE_ARG=-DFETCHCONTENT_SOURCE_DIR_RAYLIB=%~dp0build\_deps\raylib-src"
)

echo [1/3] Dang cau hinh ban dong goi standalone (Static CRT /MT + nhung RCDATA)...
if defined RAYLIB_CACHE_ARG (
    "%CMAKE_EXE%" -S "%~dp0." -B "%~dp0build-standalone" -G "Visual Studio 17 2022" -A x64 -DPLAYLIST_STANDALONE_EXE=ON "%RAYLIB_CACHE_ARG%"
) else (
    "%CMAKE_EXE%" -S "%~dp0." -B "%~dp0build-standalone" -G "Visual Studio 17 2022" -A x64 -DPLAYLIST_STANDALONE_EXE=ON
)
if %errorlevel% neq 0 (
    echo [LOI] Cau hinh CMake standalone that bai!
    if /i not "%~1"=="--no-pause" pause
    exit /b 1
)

echo.
echo [2/3] Dang bien dich PlaylistApp o che do Release (nhung 3 font + 6 bai MP3)...
"%CMAKE_EXE%" --build "%~dp0build-standalone" --config Release --target PlaylistApp
if %errorlevel% neq 0 (
    echo [LOI] Bien dich ban standalone that bai!
    if /i not "%~1"=="--no-pause" pause
    exit /b 1
)

echo.
echo [3/3] Dang xuat file thuc thi duy nhat sang dist\PlaylistStudio.exe...
if not exist "%~dp0dist" mkdir "%~dp0dist"
copy /y "%~dp0build-standalone\Release\PlaylistApp.exe" "%~dp0dist\PlaylistStudio.exe" >nul
if %errorlevel% neq 0 (
    echo [LOI] Khong the sao chep file ra thu muc dist!
    if /i not "%~1"=="--no-pause" pause
    exit /b 1
)

for %%F in ("%~dp0dist\PlaylistStudio.exe") do set "EXE_BYTES=%%~zF"
for /f %%M in ('powershell -NoProfile -Command "[math]::Round(%EXE_BYTES% / 1MB, 2)"') do set "EXE_MB=%%M"

echo.
echo [THANH CONG] Da dong goi xong 1 file .exe doc lap hoan toan!
echo   - Duong dan : %~dp0dist\PlaylistStudio.exe
echo   - Dung luong: %EXE_MB% MB (%EXE_BYTES% bytes)
echo   - Mang file nay sang bat ky may Windows 10/11 (64-bit) nao la chay ngay!
echo.
if /i not "%~1"=="--no-pause" pause
exit /b 0
