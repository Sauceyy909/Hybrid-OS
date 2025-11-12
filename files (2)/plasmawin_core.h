/**
 * PlasmaWin Translation Layer
 * Core syscall translator for running Linux applications on Windows NT kernel
 * 
 * This layer translates POSIX/Linux system calls to Windows NT equivalents
 */

#ifndef PLASMAWIN_CORE_H
#define PLASMAWIN_CORE_H

#include <windows.h>
#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================
 * CORE TRANSLATION LAYER INITIALIZATION
 * ============================================ */

/**
 * Initialize the PlasmaWin translation layer
 * Must be called before any translated syscalls
 */
int plasmawin_init(void);

/**
 * Shutdown the translation layer
 */
void plasmawin_cleanup(void);

/* ============================================
 * FILE OPERATIONS TRANSLATION
 * ============================================ */

/**
 * Linux open() → Windows CreateFile()
 */
int pw_open(const char *pathname, int flags, mode_t mode);

/**
 * Linux close() → Windows CloseHandle()
 */
int pw_close(int fd);

/**
 * Linux read() → Windows ReadFile()
 */
ssize_t pw_read(int fd, void *buf, size_t count);

/**
 * Linux write() → Windows WriteFile()
 */
ssize_t pw_write(int fd, const void *buf, size_t count);

/**
 * Linux lseek() → Windows SetFilePointer()
 */
off_t pw_lseek(int fd, off_t offset, int whence);

/* ============================================
 * PROCESS MANAGEMENT TRANSLATION
 * ============================================ */

/**
 * Linux fork() → Windows CreateProcess()
 * Note: This is complex - fork() doesn't map cleanly to Windows
 */
pid_t pw_fork(void);

/**
 * Linux execve() → Windows CreateProcess()
 */
int pw_execve(const char *filename, char *const argv[], char *const envp[]);

/**
 * Linux waitpid() → Windows WaitForSingleObject()
 */
pid_t pw_waitpid(pid_t pid, int *status, int options);

/**
 * Linux getpid() → Windows GetCurrentProcessId()
 */
pid_t pw_getpid(void);

/* ============================================
 * MEMORY MANAGEMENT TRANSLATION
 * ============================================ */

/**
 * Linux mmap() → Windows VirtualAlloc() / MapViewOfFile()
 */
void *pw_mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset);

/**
 * Linux munmap() → Windows VirtualFree() / UnmapViewOfFile()
 */
int pw_munmap(void *addr, size_t length);

/**
 * Linux mprotect() → Windows VirtualProtect()
 */
int pw_mprotect(void *addr, size_t len, int prot);

/* ============================================
 * SOCKET/NETWORK TRANSLATION
 * ============================================ */

/**
 * Linux socket() → Winsock2 socket()
 */
int pw_socket(int domain, int type, int protocol);

/**
 * Linux bind() → Winsock2 bind()
 */
int pw_bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

/**
 * Linux connect() → Winsock2 connect()
 */
int pw_connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

/* ============================================
 * FILESYSTEM EMULATION
 * ============================================ */

/**
 * Virtual /proc filesystem handler
 * Maps /proc/[pid]/... to Windows API equivalents
 */
int pw_proc_read(const char *path, char *buf, size_t size);

/**
 * Virtual /sys filesystem handler
 * Maps /sys/... to Windows Device Manager / WMI
 */
int pw_sys_read(const char *path, char *buf, size_t size);

/**
 * Virtual /dev filesystem handler
 * Maps /dev/... to Windows device paths (\\.\\...)
 */
int pw_dev_open(const char *path, int flags);

/* ============================================
 * D-BUS TRANSLATION LAYER
 * ============================================ */

/**
 * Initialize D-Bus translation to Windows Named Pipes/RPC
 */
int pw_dbus_init(void);

/**
 * Send D-Bus message (translates to Windows IPC)
 */
int pw_dbus_send(const char *destination, const char *message, size_t len);

/**
 * Receive D-Bus message (translates from Windows IPC)
 */
int pw_dbus_receive(char *buf, size_t len, int timeout_ms);

/* ============================================
 * THREAD OPERATIONS
 * ============================================ */

/**
 * Linux pthread_create() → Windows CreateThread()
 */
int pw_pthread_create(void **thread, void *attr, void *(*start_routine)(void *), void *arg);

/**
 * Linux pthread_join() → Windows WaitForSingleObject()
 */
int pw_pthread_join(void *thread, void **retval);

/* ============================================
 * FILE DESCRIPTOR MANAGEMENT
 * ============================================ */

/**
 * Internal: Map Linux fd to Windows HANDLE
 */
HANDLE pw_fd_to_handle(int fd);

/**
 * Internal: Map Windows HANDLE to Linux fd
 */
int pw_handle_to_fd(HANDLE handle);

/**
 * Internal: Register new fd/HANDLE mapping
 */
int pw_register_handle(HANDLE handle);

/* ============================================
 * PATH TRANSLATION
 * ============================================ */

/**
 * Translate Linux path to Windows path
 * Example: /home/user/file → C:\ReactOS\home\user\file
 *          /proc/123/status → [special handler]
 */
int pw_translate_path(const char *linux_path, char *windows_path, size_t size);

/**
 * Check if path is virtual filesystem (/proc, /sys, /dev)
 */
int pw_is_virtual_path(const char *path);

/* ============================================
 * ERROR HANDLING
 * ============================================ */

/**
 * Translate Windows error codes to Linux errno
 */
int pw_translate_error(DWORD windows_error);

/**
 * Get last error in Linux errno format
 */
int pw_errno(void);

/* ============================================
 * DEBUGGING / LOGGING
 * ============================================ */

/**
 * Enable detailed syscall logging
 */
void pw_enable_logging(int enable);

/**
 * Log translation event
 */
void pw_log(const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* PLASMAWIN_CORE_H */
