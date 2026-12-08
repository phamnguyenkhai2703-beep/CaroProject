@echo off
setlocal
cd /d "%~dp0"

set "RAYLIB_DIR=build\external\raylib-master"
set "RAYLIB_CHECK=%RAYLIB_DIR%\src\raylib.h"
set "ZIP_FILE=build\external\raylib-master.zip"
set "RAYLIB_URL=https://github.com/raysan5/raylib/archive/refs/heads/master.zip"

if exist "%RAYLIB_CHECK%" (
    echo [OK] Raylib da ton tai tai "%RAYLIB_DIR%". Khong can tai lai.
    pause
    exit /b 0
)

echo [1/4] Chuan bi thu muc build\external...
if not exist "build\external" mkdir "build\external"

if exist "%RAYLIB_DIR%" (
    echo [!] Phat hien thu muc raylib-master bi loi/thieu file. Dang xoa de tai lai...
    rmdir /s /q "%RAYLIB_DIR%"
)
if exist "%ZIP_FILE%" del /f /q "%ZIP_FILE%"

echo [2/4] Dang tai raylib-master tu GitHub...
powershell -NoProfile -ExecutionPolicy Bypass -Command "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -Uri '%RAYLIB_URL%' -OutFile '%ZIP_FILE%' -UseBasicParsing"
if errorlevel 1 (
    echo [LOI] Khong tai duoc file zip. Vui long kiem tra ket noi mang.
    if exist "%ZIP_FILE%" del /f /q "%ZIP_FILE%"
    pause
    exit /b 1
)

echo [3/4] Dang giai nen vao build\external...
powershell -NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -Path '%ZIP_FILE%' -DestinationPath 'build\external' -Force"
if errorlevel 1 (
    echo [LOI] Giai nen that bai.
    if exist "%ZIP_FILE%" del /f /q "%ZIP_FILE%"
    pause
    exit /b 1
)

echo [4/4] Don dep file tam va kiem tra...
if exist "%ZIP_FILE%" del /f /q "%ZIP_FILE%"

if exist "%RAYLIB_CHECK%" (
    echo [THANH CONG] Da cai xong raylib-master! Bay gio ban co the mo Visual Studio va Build.
) else (
    echo [LOI] Khong tim thay "%RAYLIB_CHECK%" sau khi giai nen.
    pause
    exit /b 1
)

pause
exit /b 0
