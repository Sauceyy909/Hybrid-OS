# HybridOS - Getting Started Guide

## Building ReactOS + KDE Plasma 6 Translation Layer

This guide will walk you through setting up your development environment and building the PlasmaWin translation layer.

---

## Prerequisites

### 1. Development Environment

You need a Windows machine (or ReactOS VM) to build this project.

**Required Software:**
- Windows 10/11 or ReactOS 0.4.14+
- Visual Studio 2022 (Community Edition is fine)
  - Include "Desktop development with C++" workload
- CMake 3.15 or later
- Git for Windows
- MinGW-w64 (alternative to VS)

**Download Links:**
- Visual Studio: https://visualstudio.microsoft.com/downloads/
- CMake: https://cmake.org/download/
- Git: https://git-scm.com/download/win
- MinGW-w64: https://www.mingw-w64.org/

### 2. ReactOS Build Environment (Optional but Recommended)

If you want to build for actual ReactOS:

```bash
# Download ReactOS Build Environment (RosBE)
# Visit: https://reactos.org/wiki/Build_Environment
```

---

## Quick Start - Building PlasmaWin

### Step 1: Clone/Create Project

```bash
# Create project directory
mkdir HybridOS
cd HybridOS

# Copy the PlasmaWin files to this directory:
# - plasmawin_core.h
# - plasmawin_core.c
# - CMakeLists.txt
# - test_plasmawin.c
```

### Step 2: Build with CMake

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake (Visual Studio)
cmake .. -G "Visual Studio 17 2022"

# Or configure with MinGW
cmake .. -G "MinGW Makefiles"

# Build
cmake --build . --config Release

# Run tests
.\Release\plasmawin_test.exe
```

### Step 3: Install

```bash
cmake --install . --prefix C:\PlasmaWin
```

---

## Development Workflow

### Project Structure

```
HybridOS/
├── plasmawin_core.h          # Main header
├── plasmawin_core.c          # Core implementation
├── test_plasmawin.c          # Test suite
├── CMakeLists.txt            # Build system
├── HYBRIDOS_ARCHITECTURE.md  # Architecture docs
├── build/                    # Build directory (gitignored)
└── docs/                     # Documentation
```

### Building in Debug Mode

```bash
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_LOGGING=ON
cmake --build .
```

### Running Tests

```bash
# Enable verbose logging
.\Debug\plasmawin_test.exe

# Should see output like:
# [PlasmaWin] PlasmaWin translation layer initialized
# Testing file operations...
# ✓ All tests passed!
```

---

## Next Steps - Full HybridOS Development

### Phase 1: Extend PlasmaWin (Start Here)

**Priority 1 - Complete Core Syscalls:**

1. **Memory Management:**
   - Implement `pw_mmap()` / `pw_munmap()`
   - Implement `pw_mprotect()`

2. **Virtual Filesystems:**
   - Implement `/proc` handlers
   - Implement `/sys` handlers
   - Implement `/dev` handlers (especially `/dev/null`, `/dev/random`)

3. **Process Management:**
   - Research Windows `fork()` alternatives
   - Implement `pw_execve()` properly
   - Implement `pw_waitpid()`

4. **Network Operations:**
   - Complete socket implementations
   - Test with real network code

**Add these to `plasmawin_core.c`:**

```c
// Example: Implementing /dev/null
int pw_dev_open(const char *path, int flags) {
    if (strcmp(path, "/dev/null") == 0) {
        HANDLE null_handle = CreateFileA(
            "NUL",
            GENERIC_READ | GENERIC_WRITE,
            0, NULL, OPEN_EXISTING, 0, NULL
        );
        return pw_register_handle(null_handle);
    }
    // ... other devices
}
```

### Phase 2: D-Bus Implementation

D-Bus is CRITICAL for Plasma. You need to either:

**Option A:** Port D-Bus daemon to Windows
- Fork: https://gitlab.freedesktop.org/dbus/dbus
- Modify to use Windows Named Pipes instead of Unix sockets

**Option B:** Create D-Bus translation layer
- Intercept D-Bus calls
- Translate to Windows IPC (Named Pipes, RPC)

**Create `dbus-win/` subdirectory:**
```bash
mkdir dbus-win
cd dbus-win
# Start porting D-Bus here
```

### Phase 3: X11 or Wayland Server

**Option A: X11 (Easier Start)**

Use existing X11 servers as reference:
- VcXsrv: https://sourceforge.net/projects/vcxsrv/
- Xming: https://sourceforge.net/projects/xming/

Modify to integrate with PlasmaWin layer.

**Option B: Wayland (More Modern)**

Port Wayland compositor:
- Weston reference compositor
- Use DirectX/GDI for rendering

**Create `display-server/` subdirectory:**
```bash
mkdir display-server
# Choose X11 or Wayland implementation
```

### Phase 4: Qt6 Integration

**Build Qt6 against PlasmaWin:**

```bash
# Clone Qt6
git clone https://github.com/qt/qt5.git
cd qt5
git checkout 6.7

# Configure Qt to use PlasmaWin
./configure -platform win32-g++ \
    -prefix C:\Qt6-PlasmaWin \
    -opensource -confirm-license \
    -nomake examples -nomake tests

# Modify Qt build to link against PlasmaWin
# Edit mkspecs/win32-g++/qmake.conf to add:
LIBS += -lplasmawin
```

### Phase 5: KDE Frameworks 6

Once Qt6 is working:

```bash
# Clone KDE Frameworks
git clone https://invent.kde.org/frameworks/kf6

# Build each framework against your modified Qt6
# Start with low-level frameworks:
# 1. extra-cmake-modules
# 2. kconfig
# 3. kcoreaddons
# 4. ki18n
# ... work your way up
```

### Phase 6: Plasma Desktop

Finally, build Plasma itself:

```bash
git clone https://invent.kde.org/plasma/plasma-desktop
cd plasma-desktop

# Configure to use your KF6 and Qt6
cmake .. -DCMAKE_PREFIX_PATH="C:\Qt6-PlasmaWin;C:\KF6"
cmake --build .
```

---

## Development Tips

### Debugging PlasmaWin

Add debug logging throughout:

```c
pw_log("Translating open(%s) to CreateFile(%s)\n", linux_path, windows_path);
```

Enable with:
```c
pw_enable_logging(1);
```

### Testing Individual Components

Create small test programs for each syscall:

```c
// test_mmap.c
#include "plasmawin_core.h"

int main() {
    plasmawin_init();
    void *ptr = pw_mmap(NULL, 4096, PROT_READ|PROT_WRITE, 
                        MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    // Test memory operations
    pw_munmap(ptr, 4096);
    plasmawin_cleanup();
    return 0;
}
```

### Performance Profiling

Use Windows Performance Analyzer to find bottlenecks:
```bash
# Record trace
wpr -start CPU -start DiskIO

# Run your application
.\plasmawin_test.exe

# Stop recording
wpr -stop profile.etl

# Analyze with Windows Performance Analyzer
```

---

## Common Issues & Solutions

### Issue: "fork() not supported"

**Solution:** Many Linux apps use fork(). You'll need to either:
1. Patch applications to use CreateProcess() instead
2. Implement fork() using Windows job objects (hard!)
3. Run those apps in Wine/WSL hybrid mode

### Issue: "D-Bus connection failed"

**Solution:** D-Bus isn't running yet. You need to:
1. Implement D-Bus daemon for Windows
2. Start it before Plasma
3. Configure session bus path

### Issue: "Cannot find shared libraries"

**Solution:** Add PlasmaWin to PATH:
```bash
set PATH=%PATH%;C:\PlasmaWin\bin
```

### Issue: "/proc not found"

**Solution:** Implement virtual filesystem handlers in `pw_proc_read()`.

---

## Testing Milestones

### Milestone 1: Basic I/O Working
- Can open/read/write/close files
- Path translation working
- Error codes correct

### Milestone 2: Simple Console App
- Can run basic C program compiled against PlasmaWin
- printf/scanf working
- File I/O working

### Milestone 3: Qt6 "Hello World"
- Simple Qt6 app runs
- Window appears
- Events work

### Milestone 4: KDE Framework App
- App using KConfig, KI18n runs
- D-Bus communication works

### Milestone 5: Plasma Shell
- Plasma shell starts
- Panel appears
- Can click things

### Milestone 6: Full Desktop
- Complete Plasma desktop
- All widgets work
- System settings functional

---

## Community & Resources

### Documentation
- ReactOS Wiki: https://reactos.org/wiki/
- KDE Developer: https://develop.kde.org/
- Qt Documentation: https://doc.qt.io/

### Similar Projects to Study
- Wine: https://source.winehq.org/
- Cygwin: https://cygwin.com/
- WSL: https://github.com/microsoft/WSL

### Getting Help
- ReactOS IRC: #reactos on Freenode
- KDE IRC: #kde-devel on Libera.Chat
- This is a HUGE project - consider:
  - Starting a Discord/Slack
  - Creating GitHub organization
  - Finding contributors

---

## Long-Term Roadmap

**Year 1:**
- ✓ PlasmaWin core complete
- ✓ Virtual filesystems working
- ✓ D-Bus ported
- ✓ X11 server integrated

**Year 2:**
- ✓ Qt6 fully functional
- ✓ KDE Frameworks 6 ported
- ✓ Basic Plasma shell running

**Year 3:**
- ✓ Full Plasma desktop
- ✓ Hardware support (your VR drivers!)
- ✓ Application compatibility
- ✓ Performance optimization

**Year 4+:**
- Polish and stability
- User testing
- Distribution building
- Community growth

---

## Your Unique Advantage

You already have:
1. **VR driver experience** (HACHI for Vive Cosmos)
2. **Linux knowledge** (Arch, Garuda, Bazzite)
3. **Systems programming** (drivers, kernel-level)

This puts you ahead of most who would attempt this!

---

## Ready to Start?

1. Build PlasmaWin test suite (above)
2. Get all tests passing
3. Implement 5 more syscalls
4. Test with real Linux app
5. Move to D-Bus implementation

**Remember:** This is a multi-year project. Start small, iterate, document everything.

Good luck! 🚀
