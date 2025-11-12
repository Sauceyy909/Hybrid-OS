@echo off
REM HybridOS Build Script
REM Quick setup for PlasmaWin translation layer

echo ========================================
echo HybridOS Build Script
echo ========================================
echo.

REM Check for CMake
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: CMake not found!
    echo Please install CMake from https://cmake.org/download/
    pause
    exit /b 1
)

REM Check for Visual Studio or MinGW
where cl >nul 2>nul
if %errorlevel% neq 0 (
    where gcc >nul 2>nul
    if %errorlevel% neq 0 (
        echo ERROR: No compiler found!
        echo Please install Visual Studio 2022 or MinGW-w64
        pause
        exit /b 1
    ) else (
        set COMPILER=MinGW
        set GENERATOR="MinGW Makefiles"
    )
) else (
    set COMPILER=Visual Studio
    set GENERATOR="Visual Studio 17 2022"
)

echo Using compiler: %COMPILER%
echo.

REM Create build directory
if not exist build mkdir build
cd build

echo Configuring CMake...
cmake .. -G %GENERATOR% -DCMAKE_BUILD_TYPE=Release -DENABLE_LOGGING=ON
if %errorlevel% neq 0 (
    echo ERROR: CMake configuration failed!
    pause
    exit /b 1
)

echo.
echo Building PlasmaWin...
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo ERROR: Build failed!
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build successful!
echo ========================================
echo.
echo Running tests...
echo.

if exist Release\plasmawin_test.exe (
    Release\plasmawin_test.exe
) else if exist plasmawin_test.exe (
    plasmawin_test.exe
) else (
    echo WARNING: Test executable not found
)

echo.
echo ========================================
echo Installation
echo ========================================
echo.
echo To install PlasmaWin, run:
echo   cmake --install . --prefix C:\PlasmaWin
echo.
echo Then add C:\PlasmaWin\bin to your PATH
echo.
pause
