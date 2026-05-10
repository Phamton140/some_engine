@echo off
:: ============================================================
::  install_tools.bat
::  Instala MinGW-w64 + CMake via winget (Windows 10/11)
::  Ejecutar como Administrador una sola vez
:: ============================================================

echo.
echo  Instalando herramientas de compilacion para SOME...
echo.

winget install --id Kitware.CMake -e --accept-source-agreements
winget install --id MSYS2.MSYS2    -e --accept-source-agreements

echo.
echo Una vez instalado MSYS2, ejecuta en la terminal MSYS2 MinGW64:
echo   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake
echo.
echo Luego agrega C:\msys64\mingw64\bin al PATH del sistema.
echo.
echo Finalmente ejecuta build.bat desde la raiz del proyecto.
pause
