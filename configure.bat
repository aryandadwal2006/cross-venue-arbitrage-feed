@echo off
REM Usage: configure.bat [Debug|Release]

REM 1. Determine build type (default to Release)
if "%1"=="" (
  set BUILD_TYPE=Release
) else (
  set BUILD_TYPE=%1
)

REM 2. Set vcpkg root (override by setting VCPKG_ROOT env var)
if "%VCPKG_ROOT%"=="" (
  set "VCPKG_ROOT=%~dp0..\vcpkg"
)

echo Configuring ArbitrageEngine...
echo   Build type: %BUILD_TYPE%
echo   vcpkg root: %VCPKG_ROOT%

REM 3. Create and enter build directory
if not exist build mkdir build
cd build

REM 4. Run CMake configuration
cmake .. ^
  -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
  -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake ^
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

echo.
echo Configuration complete.
echo To build, run:
echo   cd build && cmake --build . --config %BUILD_TYPE%
