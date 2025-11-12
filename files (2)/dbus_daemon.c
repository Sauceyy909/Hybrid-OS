/**
 * D-Bus Translation Layer for Windows
 * Translates D-Bus messages to Windows Named Pipes/RPC
 * Essential for KDE Plasma functionality
 */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DBUS_PIPE_NAME "\\\\.\\pipe\\dbus-session"
#define DBUS_SYSTEM_PIPE "\\\\.\\pipe\\dbus-system"
#define MAX_DBUS_MESSAGE 65536
#define MAX_CONNECTIONS 256

typedef struct {
    HANDLE pipe;
    char unique_name[256];
    int in_use;
    DWORD client_pid;
} dbus_connection_t;

typedef struct {
    char sender[256];
    char destination[256];
    char path[512];
    char interface[256];
    char member[256];
    int message_type;
    char *body;
    size_t body_length;
} dbus_message_t;

static dbus_connection_t connections[MAX_CONNECTIONS];
static CRITICAL_SECTION conn_lock;
static int daemon_initialized = 0;
static int next_unique_id = 1;

/* Message types */
#define DBUS_MESSAGE_TYPE_METHOD_CALL 1
#define DBUS_MESSAGE_TYPE_METHOD_RETURN 2
#define DBUS_MESSAGE_TYPE_ERROR 3
#define DBUS_MESSAGE_TYPE_SIGNAL 4

/* ============================================
 * D-BUS DAEMON INITIALIZATION
 * ============================================ */

int dbus_daemon_init(void) {
    if (daemon_initialized) {
        return 0;
    }
    
    InitializeCriticalSection(&conn_lock);
    memset(connections, 0, sizeof(connections));
    
    printf("[D-Bus] Daemon initializing...\n");
    
    // Create session bus named pipe
    HANDLE hPipe = CreateNamedPipeA(
        DBUS_PIPE_NAME,
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        MAX_CONNECTIONS,
        MAX_DBUS_MESSAGE,
        MAX_DBUS_MESSAGE,
        0,
        NULL
    );
    
    if (hPipe == INVALID_HANDLE_VALUE) {
        printf("[D-Bus] Failed to create session bus pipe: %lu\n", GetLastError());
        return -1;
    }
    
    // Create system bus named pipe
    HANDLE hSystemPipe = CreateNamedPipeA(
        DBUS_SYSTEM_PIPE,
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        MAX_CONNECTIONS,
        MAX_DBUS_MESSAGE,
        MAX_DBUS_MESSAGE,
        0,
        NULL
    );
    
    if (hSystemPipe == INVALID_HANDLE_VALUE) {
        printf("[D-Bus] Failed to create system bus pipe: %lu\n", GetLastError());
        CloseHandle(hPipe);
        return -1;
    }
    
    daemon_initialized = 1;
    printf("[D-Bus] Daemon initialized successfully\n");
    
    return 0;
}

/* ============================================
 * CONNECTION MANAGEMENT
 * ============================================ */

int dbus_create_connection(HANDLE pipe) {
    EnterCriticalSection(&conn_lock);
    
    int slot = -1;
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (!connections[i].in_use) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        LeaveCriticalSection(&conn_lock);
        return -1;
    }
    
    connections[slot].pipe = pipe;
    connections[slot].in_use = 1;
    connections[slot].client_pid = 0;
    
    // Generate unique name
    sprintf(connections[slot].unique_name, ":1.%d", next_unique_id++);
    
    LeaveCriticalSection(&conn_lock);
    
    printf("[D-Bus] New connection: %s\n", connections[slot].unique_name);
    return slot;
}

void dbus_close_connection(int conn_id) {
    if (conn_id < 0 || conn_id >= MAX_CONNECTIONS) {
        return;
    }
    
    EnterCriticalSection(&conn_lock);
    
    if (connections[conn_id].in_use) {
        printf("[D-Bus] Closing connection: %s\n", connections[conn_id].unique_name);
        CloseHandle(connections[conn_id].pipe);
        connections[conn_id].in_use = 0;
    }
    
    LeaveCriticalSection(&conn_lock);
}

/* ============================================
 * MESSAGE HANDLING
 * ============================================ */

int dbus_parse_message(const char *data, size_t len, dbus_message_t *msg) {
    // Simplified D-Bus message parsing
    // Real D-Bus uses complex binary protocol
    
    // For now, use JSON-like text format for testing
    // Format: TYPE|SENDER|DEST|PATH|IFACE|MEMBER|BODY
    
    char *buffer = (char *)malloc(len + 1);
    memcpy(buffer, data, len);
    buffer[len] = '\0';
    
    char *saveptr;
    char *token;
    
    token = strtok_r(buffer, "|", &saveptr);
    if (token) msg->message_type = atoi(token);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) strncpy(msg->sender, token, sizeof(msg->sender) - 1);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) strncpy(msg->destination, token, sizeof(msg->destination) - 1);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) strncpy(msg->path, token, sizeof(msg->path) - 1);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) strncpy(msg->interface, token, sizeof(msg->interface) - 1);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) strncpy(msg->member, token, sizeof(msg->member) - 1);
    
    token = strtok_r(NULL, "|", &saveptr);
    if (token) {
        msg->body_length = strlen(token);
        msg->body = (char *)malloc(msg->body_length + 1);
        strcpy(msg->body, token);
    }
    
    free(buffer);
    return 0;
}

int dbus_format_message(const dbus_message_t *msg, char *buffer, size_t buffer_size) {
    // Format message back to wire format
    int written = snprintf(buffer, buffer_size,
                          "%d|%s|%s|%s|%s|%s|%s",
                          msg->message_type,
                          msg->sender,
                          msg->destination,
                          msg->path,
                          msg->interface,
                          msg->member,
                          msg->body ? msg->body : "");
    
    return written;
}

/* ============================================
 * MESSAGE ROUTING
 * ============================================ */

int dbus_route_message(int sender_conn, dbus_message_t *msg) {
    printf("[D-Bus] Routing message: %s -> %s (%s.%s)\n",
           msg->sender, msg->destination, msg->interface, msg->member);
    
    // Handle special D-Bus daemon messages
    if (strcmp(msg->destination, "org.freedesktop.DBus") == 0) {
        return dbus_handle_daemon_message(sender_conn, msg);
    }
    
    // Route to destination connection
    EnterCriticalSection(&conn_lock);
    
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (connections[i].in_use &&
            (strcmp(connections[i].unique_name, msg->destination) == 0 ||
             msg->message_type == DBUS_MESSAGE_TYPE_SIGNAL)) {
            
            // Send message to this connection
            char buffer[MAX_DBUS_MESSAGE];
            int len = dbus_format_message(msg, buffer, sizeof(buffer));
            
            DWORD written;
            WriteFile(connections[i].pipe, buffer, len, &written, NULL);
            
            printf("[D-Bus] Message delivered to %s\n", connections[i].unique_name);
        }
    }
    
    LeaveCriticalSection(&conn_lock);
    return 0;
}

int dbus_handle_daemon_message(int conn_id, dbus_message_t *msg) {
    // Handle org.freedesktop.DBus method calls
    
    if (strcmp(msg->member, "Hello") == 0) {
        // Return unique name
        dbus_message_t reply = {0};
        reply.message_type = DBUS_MESSAGE_TYPE_METHOD_RETURN;
        strcpy(reply.sender, "org.freedesktop.DBus");
        strcpy(reply.destination, connections[conn_id].unique_name);
        
        reply.body = connections[conn_id].unique_name;
        reply.body_length = strlen(reply.body);
        
        char buffer[MAX_DBUS_MESSAGE];
        int len = dbus_format_message(&reply, buffer, sizeof(buffer));
        
        DWORD written;
        WriteFile(connections[conn_id].pipe, buffer, len, &written, NULL);
        
        return 0;
    }
    
    if (strcmp(msg->member, "RequestName") == 0) {
        // Grant name ownership
        dbus_message_t reply = {0};
        reply.message_type = DBUS_MESSAGE_TYPE_METHOD_RETURN;
        strcpy(reply.sender, "org.freedesktop.DBus");
        strcpy(reply.destination, connections[conn_id].unique_name);
        reply.body = "1"; // DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER
        reply.body_length = 1;
        
        char buffer[MAX_DBUS_MESSAGE];
        int len = dbus_format_message(&reply, buffer, sizeof(buffer));
        
        DWORD written;
        WriteFile(connections[conn_id].pipe, buffer, len, &written, NULL);
        
        return 0;
    }
    
    if (strcmp(msg->member, "ListNames") == 0) {
        // Return list of active names
        dbus_message_t reply = {0};
        reply.message_type = DBUS_MESSAGE_TYPE_METHOD_RETURN;
        strcpy(reply.sender, "org.freedesktop.DBus");
        strcpy(reply.destination, connections[conn_id].unique_name);
        
        // Build list of names
        char names[4096] = "[";
        EnterCriticalSection(&conn_lock);
        for (int i = 0; i < MAX_CONNECTIONS; i++) {
            if (connections[i].in_use) {
                if (strlen(names) > 1) strcat(names, ",");
                strcat(names, "\"");
                strcat(names, connections[i].unique_name);
                strcat(names, "\"");
            }
        }
        strcat(names, "]");
        LeaveCriticalSection(&conn_lock);
        
        reply.body = names;
        reply.body_length = strlen(names);
        
        char buffer[MAX_DBUS_MESSAGE];
        int len = dbus_format_message(&reply, buffer, sizeof(buffer));
        
        DWORD written;
        WriteFile(connections[conn_id].pipe, buffer, len, &written, NULL);
        
        return 0;
    }
    
    printf("[D-Bus] Unknown daemon method: %s\n", msg->member);
    return -1;
}

/* ============================================
 * MAIN DAEMON LOOP
 * ============================================ */

DWORD WINAPI dbus_connection_thread(LPVOID param) {
    int conn_id = (int)(intptr_t)param;
    HANDLE pipe = connections[conn_id].pipe;
    char buffer[MAX_DBUS_MESSAGE];
    
    printf("[D-Bus] Connection thread started for %s\n", connections[conn_id].unique_name);
    
    while (connections[conn_id].in_use) {
        DWORD bytes_read;
        BOOL success = ReadFile(pipe, buffer, sizeof(buffer), &bytes_read, NULL);
        
        if (!success || bytes_read == 0) {
            printf("[D-Bus] Connection closed: %s\n", connections[conn_id].unique_name);
            break;
        }
        
        // Parse and route message
        dbus_message_t msg = {0};
        if (dbus_parse_message(buffer, bytes_read, &msg) == 0) {
            strcpy(msg.sender, connections[conn_id].unique_name);
            dbus_route_message(conn_id, &msg);
            
            if (msg.body) {
                free(msg.body);
            }
        }
    }
    
    dbus_close_connection(conn_id);
    return 0;
}

void dbus_daemon_run(void) {
    printf("[D-Bus] Daemon running...\n");
    
    while (1) {
        // Create new named pipe instance for next client
        HANDLE hPipe = CreateNamedPipeA(
            DBUS_PIPE_NAME,
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
            MAX_CONNECTIONS,
            MAX_DBUS_MESSAGE,
            MAX_DBUS_MESSAGE,
            0,
            NULL
        );
        
        if (hPipe == INVALID_HANDLE_VALUE) {
            printf("[D-Bus] Failed to create pipe: %lu\n", GetLastError());
            Sleep(1000);
            continue;
        }
        
        // Wait for client connection
        BOOL connected = ConnectNamedPipe(hPipe, NULL) ?
                        TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        
        if (connected) {
            int conn_id = dbus_create_connection(hPipe);
            if (conn_id >= 0) {
                // Create thread to handle this connection
                HANDLE hThread = CreateThread(NULL, 0, dbus_connection_thread,
                                             (LPVOID)(intptr_t)conn_id, 0, NULL);
                if (hThread) {
                    CloseHandle(hThread);
                }
            } else {
                CloseHandle(hPipe);
            }
        } else {
            CloseHandle(hPipe);
        }
    }
}

/* ============================================
 * MAIN ENTRY POINT
 * ============================================ */

int main(int argc, char *argv[]) {
    printf("========================================\n");
    printf("D-Bus Daemon for Windows (PlasmaWin)\n");
    printf("========================================\n\n");
    
    if (dbus_daemon_init() != 0) {
        printf("Failed to initialize D-Bus daemon\n");
        return 1;
    }
    
    printf("D-Bus daemon ready\n");
    printf("Session bus: %s\n", DBUS_PIPE_NAME);
    printf("System bus: %s\n\n", DBUS_SYSTEM_PIPE);
    
    // Set environment variables for clients
    SetEnvironmentVariableA("DBUS_SESSION_BUS_ADDRESS", "tcp:host=localhost,port=0");
    
    // Run daemon
    dbus_daemon_run();
    
    return 0;
}
