@echo off
setlocal EnableExtensions

rem Compila la biblioteca con MinGW/GCC. Uso:
rem   build.bat          -> compila biblioteca.exe
rem   build.bat test     -> compila y ejecuta las pruebas
rem   build.bat clean    -> elimina artefactos

set "ROOT=%~dp0"
cd /d "%ROOT%"

set "GCC="
where gcc >nul 2>nul
if not errorlevel 1 set "GCC=gcc"
if not defined GCC if exist "C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe" set "GCC=C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe"
if not defined GCC if exist "C:\Program Files (x86)\CodeBlocks\MinGW\bin\gcc.exe" set "GCC=C:\Program Files (x86)\CodeBlocks\MinGW\bin\gcc.exe"
if not defined GCC if exist "C:\msys64\mingw64\bin\gcc.exe" set "GCC=C:\msys64\mingw64\bin\gcc.exe"

set "SRC=src\main.c src\util.c src\dates.c src\db.c src\json.c src\ui.c src\screens.c"
set "TEST_SRC=tests\test_core.c src\util.c src\dates.c src\db.c src\json.c"

if /I "%~1"=="clean" goto :clean
if /I "%~1"=="test" goto :test
if not defined GCC goto :nogcc

echo Compilando biblioteca.exe...
"%GCC%" -std=c11 -Wall -Wextra -Wpedantic -O2 -g -Isrc -o biblioteca.exe %SRC%
if errorlevel 1 goto :error
echo Listo: biblioteca.exe
exit /b 0

:test
if not defined GCC goto :nogcc
echo Compilando pruebas...
"%GCC%" -std=c11 -Wall -Wextra -Wpedantic -O2 -g -Isrc -o tests\test_core.exe %TEST_SRC%
if errorlevel 1 goto :error
echo Ejecutando pruebas...
tests\test_core.exe
exit /b %errorlevel%

:clean
if exist biblioteca.exe del /q biblioteca.exe
if exist tests\test_core.exe del /q tests\test_core.exe
if exist src\*.o del /q src\*.o
if exist tests\*.o del /q tests\*.o
echo Limpieza completada.
exit /b 0

:nogcc
echo No se encontro gcc. Instala MinGW/Code::Blocks o agrega gcc al PATH.
exit /b 1

:error
echo La compilacion fallo.
exit /b 1
