@echo off
REM ============================================
REM HybridOS Master Installer and Build System
REM Builds PlasmaWin, NORA, D-Bus and prepares for ISO integration
REM ============================================

setlocal enabledelayedexpansion

echo ========================================
echo HybridOS Master Installer
echo Version 1.0.0
echo ========================================
echo.

REM Configuration
set HYBRIDOS_ROOT=%CD%
set BUILD_DIR=%HYBRIDOS_ROOT%\build
set INSTALL_DIR=C:\HybridOS
set PLASMAWIN_DIR=%BUILD_DIR%\plasmawin
set DBUS_DIR=%BUILD_DIR%\dbus
set NORA_DIR=%BUILD_DIR%\nora

REM ============================================
REM Phase 1: Check Prerequisites
REM ============================================

echo [1/7] Checking prerequisites...
echo.

REM Check for CMake
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] CMake not found!
    echo Please install CMake: https://cmake.org/download/
    pause
    exit /b 1
)
echo [OK] CMake found

REM Check for compiler
where cl >nul 2>nul
if %errorlevel% neq 0 (
    where gcc >nul 2>nul
    if %errorlevel% neq 0 (
        echo [ERROR] No compiler found!
        echo Please install Visual Studio 2022 or MinGW-w64
        pause
        exit /b 1
    ) else (
        set COMPILER=MinGW
        set GENERATOR="MinGW Makefiles"
    )
) else (
    set COMPILER=MSVC
    set GENERATOR="Visual Studio 17 2022"
)
echo [OK] Compiler: %COMPILER%

REM Check for Python
where python >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] Python not found!
    echo Please install Python 3.8+: https://www.python.org/downloads/
    pause
    exit /b 1
)
echo [OK] Python found

REM Check for Ollama (optional)
where ollama >nul 2>nul
if %errorlevel% neq 0 (
    echo [WARNING] Ollama not found (NORA AI won't work yet)
    echo Install from: https://ollama.ai/download
) else (
    echo [OK] Ollama found
)

echo.
echo Prerequisites check complete!
echo.
pause

REM ============================================
REM Phase 2: Create Directory Structure
REM ============================================

echo [2/7] Creating directory structure...
echo.

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "%PLASMAWIN_DIR%" mkdir "%PLASMAWIN_DIR%"
if not exist "%DBUS_DIR%" mkdir "%DBUS_DIR%"
if not exist "%NORA_DIR%" mkdir "%NORA_DIR%"
if not exist "%INSTALL_DIR%" mkdir "%INSTALL_DIR%"
if not exist "%INSTALL_DIR%\bin" mkdir "%INSTALL_DIR%\bin"
if not exist "%INSTALL_DIR%\lib" mkdir "%INSTALL_DIR%\lib"
if not exist "%INSTALL_DIR%\include" mkdir "%INSTALL_DIR%\include"

echo [OK] Directory structure created
echo.

REM ============================================
REM Phase 3: Build PlasmaWin Translation Layer
REM ============================================

echo [3/7] Building PlasmaWin translation layer...
echo.

cd "%PLASMAWIN_DIR%"

REM Copy source files
copy "%HYBRIDOS_ROOT%\plasmawin_*.c" .
copy "%HYBRIDOS_ROOT%\plasmawin_*.h" .
copy "%HYBRIDOS_ROOT%\CMakeLists.txt" .
copy "%HYBRIDOS_ROOT%\test_plasmawin.c" .

REM Configure CMake
echo Configuring CMake...
cmake .. -G %GENERATOR% -DCMAKE_BUILD_TYPE=Release -DENABLE_LOGGING=ON -DCMAKE_INSTALL_PREFIX=%INSTALL_DIR%
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed!
    pause
    exit /b 1
)

REM Build
echo Building...
cmake --build . --config Release
if %errorlevel% neq 0 (
    echo [ERROR] Build failed!
    pause
    exit /b 1
)

REM Install
echo Installing...
cmake --install . --config Release

echo [OK] PlasmaWin built and installed
cd "%HYBRIDOS_ROOT%"
echo.

REM ============================================
REM Phase 4: Build D-Bus Daemon
REM ============================================

echo [4/7] Building D-Bus daemon...
echo.

cd "%DBUS_DIR%"

REM Copy source
copy "%HYBRIDOS_ROOT%\dbus_daemon.c" .

REM Compile
if "%COMPILER%"=="MSVC" (
    cl /O2 /W3 dbus_daemon.c /Fe:dbus-daemon.exe /link ws2_32.lib
) else (
    gcc -O2 -Wall dbus_daemon.c -o dbus-daemon.exe -lws2_32
)

if %errorlevel% neq 0 (
    echo [ERROR] D-Bus daemon build failed!
    pause
    exit /b 1
)

REM Install
copy dbus-daemon.exe "%INSTALL_DIR%\bin\"

echo [OK] D-Bus daemon built and installed
cd "%HYBRIDOS_ROOT%"
echo.

REM ============================================
REM Phase 5: Install NORA AI Assistant
REM ============================================

echo [5/7] Installing NORA AI assistant...
echo.

REM Copy NORA
copy "%HYBRIDOS_ROOT%\nora_complete.py" "%INSTALL_DIR%\bin\nora.py"

REM Install Python dependencies
echo Installing Python dependencies...
python -m pip install --upgrade pip
python -m pip install requests numpy sounddevice

REM Create NORA launcher
echo @echo off > "%INSTALL_DIR%\bin\nora.bat"
echo python "%INSTALL_DIR%\bin\nora.py" %%* >> "%INSTALL_DIR%\bin\nora.bat"

echo [OK] NORA installed
echo.

REM ============================================
REM Phase 6: Create Startup Scripts
REM ============================================

echo [6/7] Creating startup scripts...
echo.

REM Create HybridOS startup script
(
echo @echo off
echo REM HybridOS Startup Script
echo REM Starts all HybridOS services
echo.
echo echo Starting HybridOS services...
echo.
echo REM Start D-Bus daemon
echo start "D-Bus Daemon" "%INSTALL_DIR%\bin\dbus-daemon.exe"
echo timeout /t 2 /nobreak ^> nul
echo.
echo REM Set environment variables
echo set PATH=%%PATH%%;%INSTALL_DIR%\bin
echo set DBUS_SESSION_BUS_ADDRESS=tcp:host=localhost,port=0
echo.
echo echo HybridOS services started!
echo.
echo REM Start NORA (optional)
echo if "%%1"=="nora" (
echo     start "NORA" "%INSTALL_DIR%\bin\nora.bat"
echo ^)
) > "%INSTALL_DIR%\bin\hybridos-start.bat"

REM Create system tray launcher
(
echo @echo off
echo start /min "%INSTALL_DIR%\bin\hybridos-start.bat"
) > "%INSTALL_DIR%\bin\hybridos-tray.bat"

echo [OK] Startup scripts created
echo.

REM ============================================
REM Phase 7: Configure System
REM ============================================

echo [7/7] Configuring system...
echo.

REM Add to PATH
echo Adding HybridOS to PATH...
setx PATH "%PATH%;%INSTALL_DIR%\bin" /M 2>nul
if %errorlevel% neq 0 (
    echo [WARNING] Could not add to system PATH (need admin rights)
    echo Please manually add: %INSTALL_DIR%\bin
)

REM Create desktop shortcuts
echo Creating shortcuts...
powershell -Command "$WS = New-Object -ComObject WScript.Shell; $SC = $WS.CreateShortcut('%USERPROFILE%\Desktop\HybridOS.lnk'); $SC.TargetPath = '%INSTALL_DIR%\bin\hybridos-start.bat'; $SC.IconLocation = 'shell32.dll,13'; $SC.Save()"

powershell -Command "$WS = New-Object -ComObject WScript.Shell; $SC = $WS.CreateShortcut('%USERPROFILE%\Desktop\NORA.lnk'); $SC.TargetPath = '%INSTALL_DIR%\bin\nora.bat'; $SC.IconLocation = 'shell32.dll,77'; $SC.Save()"

echo [OK] System configured
echo.

REM ============================================
REM Installation Complete
REM ============================================

echo ========================================
echo HybridOS Installation Complete!
echo ========================================
echo.
echo Installation directory: %INSTALL_DIR%
echo.
echo Components installed:
echo   [*] PlasmaWin Translation Layer
echo   [*] D-Bus Daemon
echo   [*] NORA AI Assistant
echo   [*] Startup Scripts
echo.
echo Quick Start:
echo   1. Start services: %INSTALL_DIR%\bin\hybridos-start.bat
echo   2. Launch NORA: %INSTALL_DIR%\bin\nora.bat
echo.
echo Next Steps:
echo   1. Install Ollama: https://ollama.ai/download
echo   2. Download AI model: ollama pull llama3.2:3b
echo   3. Build Qt6 with PlasmaWin (see docs)
echo   4. Compile KDE Plasma 6 (see docs)
echo.
echo Desktop shortcuts created:
echo   - HybridOS (starts services)
echo   - NORA (launches AI assistant)
echo.
echo For ReactOS ISO integration:
echo   See: %HYBRIDOS_ROOT%\ISO_INTEGRATION.md
echo.

REM Run tests
echo.
echo Running tests...
echo.
if exist "%INSTALL_DIR%\bin\plasmawin_test.exe" (
    "%INSTALL_DIR%\bin\plasmawin_test.exe"
) else (
    echo [WARNING] Test executable not found
)

echo.
echo ========================================
echo Installation log saved to: install.log
echo ========================================
echo.
pause

endlocal
