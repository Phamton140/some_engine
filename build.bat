@echo off
:: ============================================================
::  build.bat - Script de compilación para Windows (MinGW/MSYS2)
::  Requiere: CMake + MinGW-w64 (g++ con soporte C++20)
:: ============================================================

setlocal enabledelayedexpansion

echo.
echo  ╔══════════════════════════════════════════╗
echo  ║   SOME - Sistema Ordo Magnus Engine      ║
echo  ║   Build Script - Fase 1                  ║
echo  ╚══════════════════════════════════════════╝
echo.

:: Verificar CMake
cmake --version >nul 2>&1
if errorlevel 1 (
    echo [ERROR] CMake no encontrado. Instala CMake desde https://cmake.org
    exit /b 1
)

:: Crear directorio de build
if not exist "build" mkdir build
cd build

:: Configurar
echo [1/3] Configurando con CMake...
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] Fallo en la configuracion CMake.
    echo Asegurate de tener MinGW-w64 instalado y en el PATH.
    cd ..
    exit /b 1
)

:: Compilar
echo.
echo [2/3] Compilando...
cmake --build . --target SOME -j4
if errorlevel 1 (
    echo [ERROR] Fallo en la compilacion.
    cd ..
    exit /b 1
)

cd ..

:: Copiar ejecutable a la raíz
if exist "build\SOME.exe" (
    copy /Y "build\SOME.exe" "SOME.exe" >nul
    echo.
    echo [3/3] Ejecutable generado: SOME.exe
    echo.
    echo Validando con suite PERFT (puede tardar 1-2 min)...
    echo.
    SOME.exe --suite
) else (
    echo [WARN] No se encontro SOME.exe en build\
)

echo.
echo Para cargar en Arena: Engines ^> Install New Engine ^> selecciona SOME.exe
echo.
