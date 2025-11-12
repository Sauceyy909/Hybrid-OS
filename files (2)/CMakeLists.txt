cmake_minimum_required(VERSION 3.15)
project(PlasmaWin VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Build options
option(BUILD_TESTS "Build test suite" ON)
option(ENABLE_LOGGING "Enable debug logging" ON)

# Platform check - must be Windows or ReactOS
if(NOT WIN32)
    message(FATAL_ERROR "PlasmaWin can only be built on Windows/ReactOS")
endif()

# ============================================
# PlasmaWin Core Library
# ============================================

add_library(plasmawin SHARED
    plasmawin_core.c
    plasmawin_core.h
)

target_include_directories(plasmawin PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(plasmawin
    ws2_32      # Winsock2
    kernel32    # Windows kernel
    advapi32    # Advanced Windows API
)

if(ENABLE_LOGGING)
    target_compile_definitions(plasmawin PRIVATE PLASMAWIN_LOGGING=1)
endif()

# ============================================
# Test executable
# ============================================

if(BUILD_TESTS)
    add_executable(plasmawin_test
        test_plasmawin.c
    )
    
    target_link_libraries(plasmawin_test
        plasmawin
    )
endif()

# ============================================
# Installation
# ============================================

install(TARGETS plasmawin
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(FILES plasmawin_core.h
    DESTINATION include
)

# ============================================
# Package creation
# ============================================

set(CPACK_PACKAGE_NAME "PlasmaWin")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION "Linux-to-Windows syscall translation layer")
set(CPACK_GENERATOR "ZIP")

include(CPack)
