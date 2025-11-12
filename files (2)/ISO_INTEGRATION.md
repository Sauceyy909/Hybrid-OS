# HybridOS ReactOS ISO Integration Guide

Complete guide to integrating PlasmaWin, NORA, and KDE Plasma 6 into a ReactOS ISO.

---

## Prerequisites

Before starting ISO integration, you need:

1. ✅ PlasmaWin built and tested
2. ✅ D-Bus daemon compiled
3. ✅ NORA working
4. ✅ Qt6 compiled against PlasmaWin
5. ✅ KDE Plasma 6 compiled
6. ✅ Original ReactOS ISO

---

## Tools Required

### Windows Tools:
```powershell
# Install with Chocolatey
choco install 7zip oscdimg
```

### Manual Downloads:
- **7-Zip**: https://www.7-zip.org/
- **oscdimg** (Windows ADK): https://learn.microsoft.com/en-us/windows-hardware/get-started/adk-install
- **ImgBurn** (alternative): https://www.imgburn.com/

---

## Step 1: Extract ReactOS ISO

```batch
REM Create working directory
mkdir C:\HybridOS-Build
cd C:\HybridOS-Build

REM Extract ISO
7z x ReactOS-Original.iso -o".\ReactOS-Files"

REM You should now have:
REM C:\HybridOS-Build\ReactOS-Files\
REM   ├── boot\
REM   ├── reactos\
REM   ├── bootmgr
REM   └── ...
```

---

## Step 2: Integrate PlasmaWin

### 2.1 Copy PlasmaWin Files

```batch
REM Copy PlasmaWin DLL and headers
mkdir ReactOS-Files\reactos\system32\plasmawin
copy C:\HybridOS\bin\plasmawin.dll ReactOS-Files\reactos\system32\
copy C:\HybridOS\lib\*.lib ReactOS-Files\reactos\system32\plasmawin\
copy C:\HybridOS\include\*.h ReactOS-Files\reactos\system32\plasmawin\
```

### 2.2 Register PlasmaWin in System

Create `ReactOS-Files\reactos\system32\plasmawin\register.bat`:

```batch
@echo off
REM Register PlasmaWin translation layer

REM Add to PATH
setx PATH "%PATH%;C:\ReactOS\system32\plasmawin" /M

REM Set environment variables
setx PLASMAWIN_ROOT "C:\ReactOS\system32\plasmawin" /M
setx PLASMAWIN_LOGGING "1" /M

REM Register DLL
regsvr32 /s C:\ReactOS\system32\plasmawin.dll

echo PlasmaWin registered successfully
```

---

## Step 3: Integrate D-Bus Daemon

### 3.1 Copy D-Bus Files

```batch
REM Copy D-Bus daemon
mkdir ReactOS-Files\reactos\system32\dbus
copy C:\HybridOS\bin\dbus-daemon.exe ReactOS-Files\reactos\system32\dbus\

REM Create D-Bus configuration
mkdir ReactOS-Files\reactos\etc\dbus-1
```

### 3.2 Create D-Bus Service

Create `ReactOS-Files\reactos\system32\dbus\dbus-service.bat`:

```batch
@echo off
REM D-Bus Daemon Service Starter

start "D-Bus Session Bus" /MIN C:\ReactOS\system32\dbus\dbus-daemon.exe

REM Set environment for clients
setx DBUS_SESSION_BUS_ADDRESS "tcp:host=localhost,port=0" /M

echo D-Bus daemon started
```

### 3.3 Auto-start D-Bus

Add to registry (create `ReactOS-Files\reactos\system32\dbus\autostart.reg`):

```ini
Windows Registry Editor Version 5.00

[HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Run]
"DBusDaemon"="C:\\ReactOS\\system32\\dbus\\dbus-service.bat"
```

---

## Step 4: Integrate NORA AI Assistant

### 4.1 Copy NORA Files

```batch
REM Create NORA directory
mkdir ReactOS-Files\reactos\Program Files\NORA

REM Copy NORA
copy C:\HybridOS\bin\nora.py "ReactOS-Files\reactos\Program Files\NORA\"
copy C:\HybridOS\bin\nora.bat "ReactOS-Files\reactos\Program Files\NORA\"
```

### 4.2 Create NORA Startup Items

Create `ReactOS-Files\reactos\Program Files\NORA\nora-startup.bat`:

```batch
@echo off
REM NORA AI Assistant Startup

REM Check if Ollama is running
tasklist /FI "IMAGENAME eq ollama.exe" 2>NUL | find /I /N "ollama.exe">NUL
if "%ERRORLEVEL%"=="1" (
    echo Starting Ollama...
    start /MIN "Ollama" "C:\Program Files\Ollama\ollama.exe" serve
    timeout /t 5 /nobreak > nul
)

REM Start NORA in system tray mode
start /MIN "NORA" python "C:\ReactOS\Program Files\NORA\nora.py"

echo NORA started
```

### 4.3 Create Desktop Icon

Add to `ReactOS-Files\reactos\Documents and Settings\Default User\Desktop\NORA.lnk`

---

## Step 5: Integrate Qt6 and KDE Frameworks

### 5.1 Copy Qt6 Runtime

```batch
REM Create Qt directory
mkdir "ReactOS-Files\reactos\Program Files\Qt6"

REM Copy Qt6 libraries (these must be compiled against PlasmaWin first)
xcopy /E /I "C:\Qt6-PlasmaWin\bin" "ReactOS-Files\reactos\Program Files\Qt6\bin\"
xcopy /E /I "C:\Qt6-PlasmaWin\lib" "ReactOS-Files\reactos\Program Files\Qt6\lib\"
xcopy /E /I "C:\Qt6-PlasmaWin\plugins" "ReactOS-Files\reactos\Program Files\Qt6\plugins\"
```

### 5.2 Copy KDE Frameworks 6

```batch
REM Create KDE directory
mkdir "ReactOS-Files\reactos\Program Files\KDE"

REM Copy KDE Frameworks (must be compiled first)
xcopy /E /I "C:\KF6\bin" "ReactOS-Files\reactos\Program Files\KDE\bin\"
xcopy /E /I "C:\KF6\lib" "ReactOS-Files\reactos\Program Files\KDE\lib\"
xcopy /E /I "C:\KF6\share" "ReactOS-Files\reactos\Program Files\KDE\share\"
```

---

## Step 6: Integrate KDE Plasma 6 Desktop

### 6.1 Copy Plasma Files

```batch
REM Create Plasma directory
mkdir "ReactOS-Files\reactos\Program Files\KDE\plasma"

REM Copy Plasma shell and components
xcopy /E /I "C:\Plasma6\bin" "ReactOS-Files\reactos\Program Files\KDE\plasma\bin\"
xcopy /E /I "C:\Plasma6\share\plasma" "ReactOS-Files\reactos\Program Files\KDE\share\plasma\"
```

### 6.2 Configure Plasma as Default Shell

Create `ReactOS-Files\reactos\system32\plasma-shell.bat`:

```batch
@echo off
REM Plasma Desktop Shell Launcher

REM Set environment
set QT_PLUGIN_PATH=C:\ReactOS\Program Files\Qt6\plugins
set QML2_IMPORT_PATH=C:\ReactOS\Program Files\Qt6\qml
set KDEDIRS=C:\ReactOS\Program Files\KDE
set PATH=%PATH%;C:\ReactOS\Program Files\Qt6\bin;C:\ReactOS\Program Files\KDE\bin

REM Start D-Bus if not running
call C:\ReactOS\system32\dbus\dbus-service.bat

REM Wait for D-Bus
timeout /t 2 /nobreak > nul

REM Start Plasma Shell
start "Plasma Desktop" "C:\ReactOS\Program Files\KDE\plasma\bin\plasmashell.exe"

REM Start Plasma services
start "KWin" "C:\ReactOS\Program Files\KDE\plasma\bin\kwin_x11.exe"

echo Plasma Desktop started
pause
```

### 6.3 Set Plasma as Default

Modify `ReactOS-Files\reactos\system32\userinit.exe` or create alternative launcher:

Create `ReactOS-Files\reactos\system32\hybridos-session.bat`:

```batch
@echo off
REM HybridOS Session Starter

REM Initialize PlasmaWin
call C:\ReactOS\system32\plasmawin\register.bat

REM Start services
call C:\ReactOS\system32\dbus\dbus-service.bat

REM Launch Plasma Desktop
call C:\ReactOS\system32\plasma-shell.bat
```

---

## Step 7: Add HybridOS Branding

### 7.1 Boot Screen

Replace boot logo:
```batch
copy HybridOS-Logo.bmp ReactOS-Files\boot\bootlogo.bmp
```

### 7.2 Desktop Wallpaper

```batch
copy HybridOS-Wallpaper.jpg "ReactOS-Files\reactos\Documents and Settings\Default User\Local Settings\Application Data\Microsoft\Wallpaper1.bmp"
```

### 7.3 System Information

Modify `ReactOS-Files\reactos\system32\winver.exe` resources to show "HybridOS"

---

## Step 8: Create First-Run Setup

Create `ReactOS-Files\reactos\system32\hybridos-setup.bat`:

```batch
@echo off
REM HybridOS First Run Setup

echo ========================================
echo Welcome to HybridOS!
echo ========================================
echo.
echo HybridOS combines:
echo   - ReactOS Windows NT kernel
echo   - KDE Plasma 6 desktop
echo   - PlasmaWin translation layer
echo   - NORA AI assistant
echo.
echo Setting up your system...
echo.

REM Install Ollama
echo [1/5] Installing Ollama...
if exist "C:\Program Files\Ollama\ollama.exe" (
    echo Ollama already installed
) else (
    echo Please download Ollama from: https://ollama.ai/download
    echo Press any key after installation...
    pause >nul
)

REM Download AI model
echo [2/5] Downloading AI model...
"C:\Program Files\Ollama\ollama.exe" pull llama3.2:3b

REM Register PlasmaWin
echo [3/5] Registering PlasmaWin...
call C:\ReactOS\system32\plasmawin\register.bat

REM Start services
echo [4/5] Starting services...
call C:\ReactOS\system32\dbus\dbus-service.bat

REM Configure auto-start
echo [5/5] Configuring auto-start...
reg import C:\ReactOS\system32\dbus\autostart.reg

echo.
echo ========================================
echo Setup complete!
echo ========================================
echo.
echo HybridOS is ready to use.
echo.
echo Quick tips:
echo   - Press Win+K to launch NORA
echo   - Right-click desktop for Plasma settings
echo   - All Windows apps still work!
echo.
echo Restarting to Plasma Desktop...
pause

REM Launch Plasma
call C:\ReactOS\system32\plasma-shell.bat
```

---

## Step 9: Rebuild ISO

### 9.1 Using oscdimg (Windows ADK)

```batch
cd C:\HybridOS-Build

oscdimg -m -o -u2 -udfver102 -bootdata:2#p0,e,b"ReactOS-Files\boot\etfsboot.com"#pEF,e,b"ReactOS-Files\efi\boot\bootx64.efi" ReactOS-Files HybridOS-v1.0.iso
```

### 9.2 Using ImgBurn (GUI)

1. Open ImgBurn
2. Mode → Create → Create image from files/folders
3. Source → Browse to `ReactOS-Files\`
4. Advanced → Bootable Disc
   - Boot Image: `ReactOS-Files\boot\etfsboot.com`
   - Platform ID: x86
5. Destination → `HybridOS-v1.0.iso`
6. Click Build

---

## Step 10: Test ISO

### 10.1 Virtual Machine Test

```batch
REM Using VirtualBox
"C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" createvm --name "HybridOS-Test" --ostype Windows10_64 --register

"C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" modifyvm "HybridOS-Test" --memory 4096 --vram 128 --cpus 2

"C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" storagectl "HybridOS-Test" --name "IDE" --add ide

"C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" storageattach "HybridOS-Test" --storagectl "IDE" --port 0 --device 0 --type dvddrive --medium HybridOS-v1.0.iso

REM Start VM
"C:\Program Files\Oracle\VirtualBox\VBoxManage.exe" startvm "HybridOS-Test"
```

### 10.2 Testing Checklist

- [ ] System boots
- [ ] PlasmaWin initializes
- [ ] D-Bus daemon starts
- [ ] Plasma desktop appears
- [ ] NORA launches
- [ ] Can open Windows apps
- [ ] VR drivers work (if hardware present)
- [ ] Network functions
- [ ] File operations work

---

## Step 11: Burn to Physical Media

### USB Drive:

```batch
REM Using Rufus
rufus.exe
REM Select:
REM - Device: Your USB drive
REM - Boot selection: HybridOS-v1.0.iso
REM - Partition scheme: GPT
REM - Target system: UEFI
REM Click START
```

### DVD:

```batch
REM Using ImgBurn
imgburn.exe
REM Mode → Write image file to disc
REM Source → HybridOS-v1.0.iso
REM Write Speed → 8x or slower
REM Click Write
```

---

## Troubleshooting

### Issue: ISO won't boot
**Solution:** Check boot files are present:
- `\boot\etfsboot.com`
- `\efi\boot\bootx64.efi`

### Issue: Plasma doesn't start
**Solution:** Check logs:
- `C:\ReactOS\system32\plasmawin\plasmawin.log`
- `C:\ReactOS\system32\dbus\dbus.log`

### Issue: NORA can't connect
**Solution:** Ensure Ollama is running:
```batch
tasklist | find "ollama"
```

### Issue: Missing DLLs
**Solution:** Copy all Qt6/KDE dependencies:
```batch
dumpbin /dependents plasma shell.exe
REM Copy all listed DLLs
```

---

## Advanced: Automated ISO Builder Script

Create `build-hybrid os-iso.bat`:

```batch
@echo off
REM Automated HybridOS ISO Builder

set SOURCE_ISO=ReactOS-Original.iso
set OUTPUT_ISO=HybridOS-v1.0.iso
set WORK_DIR=C:\HybridOS-Build

echo Building HybridOS ISO...
echo.

REM Extract
echo [1/4] Extracting ReactOS ISO...
7z x "%SOURCE_ISO%" -o"%WORK_DIR%\ReactOS-Files"

REM Integrate components
echo [2/4] Integrating HybridOS components...
call integrate-plasmawin.bat
call integrate-dbus.bat
call integrate-nora.bat
call integrate-plasma.bat

REM Rebuild
echo [3/4] Rebuilding ISO...
oscdimg -m -o -u2 -udfver102 -bootdata:2#p0,e,b"%WORK_DIR%\ReactOS-Files\boot\etfsboot.com"#pEF,e,b"%WORK_DIR%\ReactOS-Files\efi\boot\bootx64.efi" "%WORK_DIR%\ReactOS-Files" "%OUTPUT_ISO%"

REM Test
echo [4/4] Testing ISO...
VBoxManage createvm --name "HybridOS-Test" --register
REM ... (rest of VM setup)

echo.
echo ========================================
echo HybridOS ISO built successfully!
echo Output: %OUTPUT_ISO%
echo ========================================
```

---

## Distribution

### Create Release Package

```batch
mkdir HybridOS-v1.0-Release
copy HybridOS-v1.0.iso HybridOS-v1.0-Release\
copy README.md HybridOS-v1.0-Release\
copy LICENSE.txt HybridOS-v1.0-Release\

REM Create checksum
certutil -hashfile HybridOS-v1.0.iso SHA256 > HybridOS-v1.0-Release\SHA256SUMS.txt

REM Compress
7z a -tzip HybridOS-v1.0-Release.zip HybridOS-v1.0-Release\
```

---

## Next Steps

1. **Beta Testing**: Distribute to testers
2. **Documentation**: Write user manual
3. **Website**: Create hybridOS.org
4. **Community**: Start Discord/Forum
5. **Continuous Integration**: Automate builds

---

**Congratulations! You've created a custom HybridOS ISO!** 🎉
