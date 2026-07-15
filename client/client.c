/*
 * Distributed Chat Client
 * Cross-platform chat client using sockets
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "../common/utils.h"
#include "../common/protocol.h"
#include "client.h"

/* Global state */
static client_state_t g_state;
static volatile int g_running = 1;

/* Signal handler */
#ifdef _WIN32
BOOL WINAPI signal_handler(DWORD sig) {
    if (sig == CTRL_C_EVENT || sig == CTRL_BREAK_EVENT) {
        printf("\nDisconnecting...\n");
        g_running = 0;
        g_state.running = 0;
        return TRUE;
    }
    return FALSE;
}
#else
void signal_handler(int sig) {
    (void)sig;
    printf("\nDisconnecting...\n");
    g_running = 0;
    g_state.running = 0;
}
#endif

void client_state_init(client_state_t *state, socket_t sock) {
    state->sock = sock;
    strcpy(state->username, "Unknown");
    strcpy(state->current_room, DEFAULT_ROOM);
    state->running = 1;
    mutex_init(&state->print_mutex);
}

void client_state_cleanup(client_state_t *state) {
    mutex_destroy(&state->print_mutex);
}

void safe_print(client_state_t *state, const char *fmt, ...) {
    mutex_lock(&state->print_mutex);

    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    fflush(stdout);

    mutex_unlock(&state->print_mutex);
}

socket_t connect_to_server(const char *host, int port) {
    socket_t sock;
    struct sockaddr_in server_addr;

    /* Create socket */
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCK) {
        perror("Socket creation failed");
        return INVALID_SOCK;
    }

    /* Configure server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    /* Convert IP address */
    server_addr.sin_addr.s_addr = inet_addr(host);
    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        /* Try to resolve hostname */
        struct hostent *he = gethostbyname(host);
        if (!he) {
            fprintf(stderr, "Invalid address: %s\n", host);
            CLOSE_SOCKET(sock);
            return INVALID_SOCK;
        }
        memcpy(&server_addr.sin_addr, he->h_addr_list[0], he->h_length);
    }

    /* Connect */
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        CLOSE_SOCKET(sock);
        return INVALID_SOCK;
    }

    return sock;
}

THREAD_FUNC receive_thread(void *arg) {
    client_state_t *state = (client_state_t *)arg;
    char buffer[MSG_TOTAL_MAX];

    while (state->running && g_running) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(state->sock, buffer, sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            if (g_running) {
                safe_print(state, "\n[ERROR] Disconnected from server\n");
            }
            state->running = 0;
            g_running = 0;
            break;
        }

        /* Parse message */
        message_t msg;
        if (msg_decode(buffer, &msg) == 0) {
            display_message(msg.type, msg.payload);

            /* Update local state based on server messages */
            if (strcmp(msg.type, MSG_TYPE_JOIN) == 0) {
                /* User joined notification */
            } else if (strcmp(msg.type, MSG_TYPE_LEAVE) == 0) {
                /* User left notification */
            } else if (strcmp(msg.type, MSG_TYPE_ACK) == 0) {
                /* Check if it's a room change acknowledgment */
                if (strncmp(msg.payload, "Joined room ", 12) == 0) {
                    strncpy(state->current_room, msg.payload + 12, ROOMNAME_MAX - 1);
                } else if (strcmp(msg.payload, "Left room, joined #general") == 0) {
                    strcpy(state->current_room, DEFAULT_ROOM);
                }
            }
        }
    }

    THREAD_RETURN;
}

THREAD_FUNC send_thread(void *arg) {
    client_state_t *state = (client_state_t *)arg;
    char input[MSG_PAYLOAD_MAX];

    while (state->running && g_running) {
        /* Print prompt */
        safe_print(state, "%s> ", state->username);

        /* Read input */
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }

        /* Remove newline */
        input[strcspn(input, "\r\n")] = '\0';

        /* Skip empty input */
        if (strlen(input) == 0) continue;

        /* Send to server */
        int bytes = send(state->sock, input, (int)strlen(input), 0);
        if (bytes < 0) {
            safe_print(state, "[ERROR] Failed to send message\n");
            break;
        }

        /* Handle local quit */
        if (strcmp(input, "/quit") == 0) {
            state->running = 0;
            g_running = 0;
            break;
        }
    }

    THREAD_RETURN;
}

void display_message(const char *type, const char *payload) {
    if (strcmp(type, MSG_TYPE_MSG) == 0) {
        printf("\r%s\n", payload);
    } else if (strcmp(type, MSG_TYPE_PRIVMSG) == 0) {
        printf("\r%s%s%s\n", COLOR_MAGENTA, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_JOIN) == 0) {
        printf("\r%s[JOIN] %s%s\n", COLOR_GREEN, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_LEAVE) == 0) {
        printf("\r%s[LEAVE] %s%s\n", COLOR_YELLOW, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_ACK) == 0) {
        printf("\r%s[SERVER] %s%s\n", COLOR_CYAN, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_ERROR) == 0) {
        printf("\r%s[ERROR] %s%s\n", COLOR_RED, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_ROOMS) == 0) {
        printf("\r%s[ROOMS] %s%s\n", COLOR_BLUE, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_ONLINE) == 0) {
        printf("\r%s[ONLINE] %s%s\n", COLOR_BLUE, payload, COLOR_RESET);
    } else if (strcmp(type, MSG_TYPE_WHO) == 0) {
        printf("\r%s[WHO] %s%s\n", COLOR_BLUE, payload, COLOR_RESET);
    } else {
        printf("\r[%s] %s\n", type, payload);
    }
}

int main(int argc, char *argv[]) {
    const char *host = "127.0.0.1";
    int port = DEFAULT_PORT;

    /* Parse command line arguments */
    if (argc > 1) {
        host = argv[1];
    }
    if (argc > 2) {
        port = atoi(argv[2]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port: %s\n", argv[2]);
            return 1;
        }
    }

    /* Initialize platform */
    if (platform_init() != 0) {
        fprintf(stderr, "Platform initialization failed\n");
        return 1;
    }

    /* Setup signal handler */
    #ifdef _WIN32
    SetConsoleCtrlHandler(signal_handler, TRUE);
    #else
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    #endif

    printf("========================================\n");
    printf("    Distributed Chat Client\n");
    printf("========================================\n");
    printf("Connecting to %s:%d...\n", host, port);

    /* Connect to server */
    socket_t sock = connect_to_server(host, port);
    if (sock == INVALID_SOCK) {
        fprintf(stderr, "Failed to connect to server\n");
        platform_cleanup();
        return 1;
    }

    printf("Connected!\n");
    printf("========================================\n\n");

    /* Initialize client state */
    client_state_init(&g_state, sock);

    /* Start receive thread */
    thread_t recv_tid;
    if (thread_create(&recv_tid, receive_thread, &g_state) != 0) {
        fprintf(stderr, "Failed to create receive thread\n");
        CLOSE_SOCKET(sock);
        platform_cleanup();
        return 1;
    }

    /* Run send thread in main thread */
    send_thread(&g_state);

    /* Cleanup */
    g_state.running = 0;
    CLOSE_SOCKET(sock);

    #ifdef _WIN32
    WaitForSingleObject(recv_tid, 2000);
    CloseHandle(recv_tid);
    #else
    /* Give receive thread a moment to finish */
    usleep(100000);
    #endif

    client_state_cleanup(&g_state);
    platform_cleanup();

    printf("Disconnected.\n");
    return 0;
}
