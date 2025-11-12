/**
 * PlasmaWin Test Suite
 * Tests basic syscall translation functionality
 */

#include "plasmawin_core.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

void test_initialization() {
    printf("Testing PlasmaWin initialization...\n");
    assert(plasmawin_init() == 0);
    printf("✓ PlasmaWin initialized successfully\n");
}

void test_file_operations() {
    printf("\nTesting file operations...\n");
    
    const char *test_file = "test_file.txt";
    const char *test_data = "Hello from PlasmaWin!\n";
    
    // Test open for writing
    int fd = pw_open(test_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0);
    printf("✓ Created file (fd=%d)\n", fd);
    
    // Test write
    ssize_t written = pw_write(fd, test_data, strlen(test_data));
    assert(written == strlen(test_data));
    printf("✓ Wrote %zd bytes\n", written);
    
    // Test close
    assert(pw_close(fd) == 0);
    printf("✓ Closed file\n");
    
    // Test open for reading
    fd = pw_open(test_file, O_RDONLY, 0);
    assert(fd >= 0);
    printf("✓ Opened file for reading (fd=%d)\n", fd);
    
    // Test read
    char buffer[256];
    ssize_t bytes_read = pw_read(fd, buffer, sizeof(buffer) - 1);
    assert(bytes_read > 0);
    buffer[bytes_read] = '\0';
    printf("✓ Read %zd bytes: %s", bytes_read, buffer);
    
    // Verify data
    assert(strcmp(buffer, test_data) == 0);
    printf("✓ Data verification passed\n");
    
    // Test seek
    off_t pos = pw_lseek(fd, 0, SEEK_SET);
    assert(pos == 0);
    printf("✓ Seek to beginning\n");
    
    // Close
    assert(pw_close(fd) == 0);
    printf("✓ All file operations passed\n");
}

void test_process_operations() {
    printf("\nTesting process operations...\n");
    
    // Test getpid
    pid_t pid = pw_getpid();
    assert(pid > 0);
    printf("✓ Current PID: %d\n", pid);
    
    // Note: fork() will fail with ENOSYS - this is expected
    pid_t child = pw_fork();
    assert(child == -1);
    printf("✓ fork() correctly returns ENOSYS (not yet implemented)\n");
}

void test_path_translation() {
    printf("\nTesting path translation...\n");
    
    char windows_path[MAX_PATH];
    
    // Test absolute path
    pw_translate_path("/home/user/test.txt", windows_path, sizeof(windows_path));
    printf("  /home/user/test.txt → %s\n", windows_path);
    
    // Test virtual paths
    assert(pw_is_virtual_path("/proc/cpuinfo") == 1);
    assert(pw_is_virtual_path("/sys/class") == 1);
    assert(pw_is_virtual_path("/dev/null") == 1);
    assert(pw_is_virtual_path("/home/user") == 0);
    printf("✓ Virtual path detection working\n");
}

void test_fd_management() {
    printf("\nTesting file descriptor management...\n");
    
    // stdin/stdout/stderr should be pre-allocated
    HANDLE h_stdin = pw_fd_to_handle(0);
    HANDLE h_stdout = pw_fd_to_handle(1);
    HANDLE h_stderr = pw_fd_to_handle(2);
    
    assert(h_stdin != INVALID_HANDLE_VALUE);
    assert(h_stdout != INVALID_HANDLE_VALUE);
    assert(h_stderr != INVALID_HANDLE_VALUE);
    
    printf("✓ Standard file descriptors mapped correctly\n");
}

void test_error_translation() {
    printf("\nTesting error translation...\n");
    
    // Test various Windows errors
    assert(pw_translate_error(ERROR_FILE_NOT_FOUND) == ENOENT);
    assert(pw_translate_error(ERROR_ACCESS_DENIED) == EACCES);
    assert(pw_translate_error(ERROR_ALREADY_EXISTS) == EEXIST);
    
    printf("✓ Error code translation working\n");
}

int main(int argc, char *argv[]) {
    printf("========================================\n");
    printf("PlasmaWin Translation Layer Test Suite\n");
    printf("========================================\n\n");
    
    // Enable logging
    pw_enable_logging(1);
    
    // Run tests
    test_initialization();
    test_fd_management();
    test_path_translation();
    test_error_translation();
    test_process_operations();
    test_file_operations();
    
    // Cleanup
    plasmawin_cleanup();
    
    printf("\n========================================\n");
    printf("All tests passed! ✓\n");
    printf("========================================\n");
    
    return 0;
}
