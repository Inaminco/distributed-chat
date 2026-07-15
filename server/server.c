/*
 * Distributed Chat Server
 * Cross-platform multi-client chat server using sockets
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "../common/utils.h"
#include "../common/protocol.h"
#include "client_manager.h"
#include "room_manager.h"

/* Global state */
static client_manager_t g_clients;
static room_manager_t g_rooms;
static volatile int g_running = 1;
static socket_t g_server_sock = INVALID_SOCK;

/* Signal handler for graceful shutdown */
#ifdef _WIN32
BOOL WINAPI signal_handler(DWORD sig) {
    if (sig == CTRL_C_EVENT || sig == CTRL_BREAK_EVENT) {
        printf("\n[SERVER] Shutting down...\n");
        g_running = 0;
        return TRUE;
    }
    return FALSE;
}
#else
void signal_handler(int sig) {
    (void)sig;
    printf("\n[SERVER] Shutting down...\n");
    g_running = 0;
}
#endif

/* Send message to client */
static int send_to_client(socket_t sock, const char *type, const char *payload) {
    char msg[MSG_TOTAL_MAX];
    int len = msg_encode(msg, sizeof(msg), type, payload);
    if (len < 0) return -1;
    return send(sock, msg, len, 0);
}

/* Broadcast message to all clients */
static void broadcast_message(const char *type, const char *payload, socket_t exclude) {
    char msg[MSG_TOTAL_MAX];
    int len = msg_encode(msg, sizeof(msg), type, payload);
    if (len < 0) return;
    client_broadcast(&g_clients, msg, exclude);
}

/* Broadcast message to room */
static void broadcast_room_message(const char *room, const char *type, const char *payload, socket_t exclude) {
    char msg[MSG_TOTAL_MAX];
    int len = msg_encode(msg, sizeof(msg), type, payload);
    if (len < 0) return;
    client_broadcast_room(&g_clients, room, msg, exclude);
}

/* Handle user command */
static void handle_command(socket_t sock, client_t *client, const char *cmd) {
    char response[MSG_PAYLOAD_MAX];

    /* /nick <name> - Change username */
    if (strncmp(cmd, "/nick ", 6) == 0) {
        const char *new_nick = cmd + 6;
        if (strlen(new_nick) == 0 || strlen(new_nick) >= USERNAME_MAX) {
            send_to_client(sock, MSG_TYPE_ERROR, "Usage: /nick <username>");
            return;
        }

        int result = client_set_username(&g_clients, sock, new_nick);
        if (result == 0) {
            snprintf(response, sizeof(response), "Username changed to %s", new_nick);
            send_to_client(sock, MSG_TYPE_ACK, response);
        } else if (result == -2) {
            send_to_client(sock, MSG_TYPE_ERROR, "Username already taken");
        } else {
            send_to_client(sock, MSG_TYPE_ERROR, "Failed to change username");
        }
    }
    /* /join <room> - Join a room */
    else if (strncmp(cmd, "/join ", 6) == 0) {
        const char *room_name = cmd + 6;
        if (strlen(room_name) == 0 || strlen(room_name) >= ROOMNAME_MAX) {
            send_to_client(sock, MSG_TYPE_ERROR, "Usage: /join <room_name>");
            return;
        }

        /* Leave current room */
        room_user_leave(&g_rooms, client->current_room);

        /* Join new room */
        room_user_join(&g_rooms, room_name);
        client_set_room(&g_clients, sock, room_name);

        snprintf(response, sizeof(response), "Joined room %s", room_name);
        send_to_client(sock, MSG_TYPE_ACK, response);

        /* Notify room */
        snprintf(response, sizeof(response), "%s has joined %s", client->username, room_name);
        broadcast_room_message(room_name, MSG_TYPE_JOIN, response, INVALID_SOCK);
    }
    /* /leave - Leave current room */
    else if (strcmp(cmd, "/leave") == 0) {
        if (strcmp(client->current_room, DEFAULT_ROOM) == 0) {
            send_to_client(sock, MSG_TYPE_ERROR, "Cannot leave the default room");
            return;
        }

        snprintf(response, sizeof(response), "%s has left %s", client->username, client->current_room);
        broadcast_room_message(client->current_room, MSG_TYPE_LEAVE, response, INVALID_SOCK);

        room_user_leave(&g_rooms, client->current_room);
        client_set_room(&g_clients, sock, DEFAULT_ROOM);

        send_to_client(sock, MSG_TYPE_ACK, "Left room, joined #general");
    }
    /* /rooms - List available rooms */
    else if (strcmp(cmd, "/rooms") == 0) {
        char room_list[MSG_PAYLOAD_MAX];
        room_get_list(&g_rooms, room_list, sizeof(room_list));
        send_to_client(sock, MSG_TYPE_ROOMS, room_list);
    }
    /* /who - List users in current room */
    else if (strcmp(cmd, "/who") == 0) {
        /* This would need to iterate through clients in the same room */
        /* Simplified version for now */
        send_to_client(sock, MSG_TYPE_WHO, "User list feature - implement room filtering");
    }
    /* /online - List all online users */
    else if (strcmp(cmd, "/online") == 0) {
        char user_list[MSG_PAYLOAD_MAX] = "";

        /* This would need client_manager to provide a list */
        /* Simplified version */
        snprintf(user_list, sizeof(user_list), "%d users online", client_get_count(&g_clients));
        send_to_client(sock, MSG_TYPE_ONLINE, user_list);
    }
    /* /me <action> - Action message */
    else if (strncmp(cmd, "/me ", 4) == 0) {
        const char *action = cmd + 4;
        if (strlen(action) == 0) {
            send_to_client(sock, MSG_TYPE_ERROR, "Usage: /me <action>");
            return;
        }

        snprintf(response, sizeof(response), "* %s %s", client->username, action);
        broadcast_room_message(client->current_room, MSG_TYPE_MSG, response, INVALID_SOCK);
    }
    /* /quit - Disconnect */
    else if (strcmp(cmd, "/quit") == 0) {
        send_to_client(sock, MSG_TYPE_ACK, "Goodbye!");
        client->active = 0;
    }
    /* /help - Show commands */
    else if (strcmp(cmd, "/help") == 0) {
        snprintf(response, sizeof(response),
            "Available commands:\n"
            "  /nick <name>     - Change username\n"
            "  /join <room>     - Join a room\n"
            "  /leave           - Leave current room\n"
            "  /rooms           - List rooms\n"
            "  /who             - List users in room\n"
            "  /online          - List online users\n"
            "  /me <action>     - Action message\n"
            "  /msg <user> <msg> - Private message\n"
            "  /quit            - Disconnect\n"
            "  /help            - Show this help");
        send_to_client(sock, MSG_TYPE_ACK, response);
    }
    /* /msg <user> <message> - Private message */
    else if (strncmp(cmd, "/msg ", 5) == 0) {
        const char *rest = cmd + 5;
        const char *space = strchr(rest, ' ');
        if (!space) {
            send_to_client(sock, MSG_TYPE_ERROR, "Usage: /msg <username> <message>");
            return;
        }

        int nick_len = (int)(space - rest);
        char target_nick[USERNAME_MAX];
        if (nick_len >= USERNAME_MAX) nick_len = USERNAME_MAX - 1;
        strncpy(target_nick, rest, nick_len);
        target_nick[nick_len] = '\0';

        const char *message = space + 1;
        client_t *target = client_find_by_username(&g_clients, target_nick);
        if (!target) {
            send_to_client(sock, MSG_TYPE_ERROR, "User not found");
            return;
        }

        /* Send to target */
        snprintf(response, sizeof(response), "[PM from %s] %s", client->username, message);
        send_to_client(target->sock, MSG_TYPE_PRIVMSG, response);

        /* Echo to sender */
        snprintf(response, sizeof(response), "[PM to %s] %s", target_nick, message);
        send_to_client(sock, MSG_TYPE_PRIVMSG, response);
    }
    else {
        send_to_client(sock, MSG_TYPE_ERROR, "Unknown command. Type /help for available commands.");
    }
}

/* Handle client connection */
static void *handle_client(void *arg) {
    socket_t client_sock = *(socket_t *)arg;
    free(arg);

    char buffer[MSG_TOTAL_MAX];
    char username[USERNAME_MAX];
    char response[MSG_PAYLOAD_MAX];

    /* Generate default username */
    snprintf(username, USERNAME_MAX, "Guest%d", (int)client_sock);

    /* Add client */
    client_add(&g_clients, client_sock, username);

    /* Send welcome message */
    snprintf(response, sizeof(response),
        "Welcome to the chat server!\n"
        "Your default nickname is: %s\n"
        "Type /help for available commands.",
        username);
    send_to_client(client_sock, MSG_TYPE_ACK, response);

    /* Notify others */
    snprintf(response, sizeof(response), "%s has joined the server", username);
    broadcast_message(MSG_TYPE_JOIN, response, client_sock);

    /* Join default room */
    room_user_join(&g_rooms, DEFAULT_ROOM);

    /* Main receive loop */
    while (g_running) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            /* Client disconnected */
            break;
        }

        /* Remove newline */
        buffer[strcspn(buffer, "\r\n")] = '\0';

        if (strlen(buffer) == 0) continue;

        /* Check if it's a command */
        if (buffer[0] == '/') {
            handle_command(client_sock, client_find_by_socket(&g_clients, client_sock), buffer);
        } else {
            /* Regular message - broadcast to room */
            client_t *client = client_find_by_socket(&g_clients, client_sock);
            if (client) {
                snprintf(response, sizeof(response), "[%s] %s: %s",
                        client->current_room, client->username, buffer);
                broadcast_message(MSG_TYPE_MSG, response, client_sock);
            }
        }
    }

    /* Client disconnected - cleanup */
    client_t *client = client_find_by_socket(&g_clients, client_sock);
    if (client) {
        /* Leave room */
        room_user_leave(&g_rooms, client->current_room);

        /* Notify others */
        snprintf(response, sizeof(response), "%s has left the server", client->username);
        broadcast_message(MSG_TYPE_LEAVE, response, client_sock);
    }

    /* Remove client */
    client_remove(&g_clients, client_sock);

    printf("[SERVER] Client disconnected (socket: %d)\n", (int)client_sock);
    return NULL;
}

/* Create server socket */
static socket_t create_server_socket(int port) {
    socket_t server_sock;
    struct sockaddr_in server_addr;

    /* Create socket */
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCK) {
        perror("Socket creation failed");
        return INVALID_SOCK;
    }

    /* Set socket options */
    int opt = 1;
    #ifdef _WIN32
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
    #else
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    #endif

    /* Configure server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    /* Bind */
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        CLOSE_SOCKET(server_sock);
        return INVALID_SOCK;
    }

    /* Listen */
    if (listen(server_sock, 10) < 0) {
        perror("Listen failed");
        CLOSE_SOCKET(server_sock);
        return INVALID_SOCK;
    }

    return server_sock;
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;

    /* Parse command line arguments */
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port: %s\n", argv[1]);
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

    /* Initialize managers */
    client_manager_init(&g_clients);
    room_manager_init(&g_rooms);

    /* Create server socket */
    g_server_sock = create_server_socket(port);
    if (g_server_sock == INVALID_SOCK) {
        fprintf(stderr, "Failed to create server socket\n");
        platform_cleanup();
        return 1;
    }

    printf("========================================\n");
    printf("    Distributed Chat Server\n");
    printf("========================================\n");
    printf("Server running on port %d\n", port);
    printf("Press Ctrl+C to shutdown\n");
    printf("========================================\n\n");

    /* Main accept loop */
    while (g_running) {
        struct sockaddr_in client_addr;
        #ifdef _WIN32
        int addr_len = sizeof(client_addr);
        #else
        socklen_t addr_len = sizeof(client_addr);
        #endif

        socket_t client_sock = accept(g_server_sock, (struct sockaddr *)&client_addr, &addr_len);
        if (client_sock == INVALID_SOCK) {
            if (g_running) {
                perror("Accept failed");
            }
            continue;
        }

        printf("[SERVER] New connection from %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        /* Create thread for client */
        socket_t *sock_ptr = (socket_t *)malloc(sizeof(socket_t));
        if (!sock_ptr) {
            CLOSE_SOCKET(client_sock);
            continue;
        }
        *sock_ptr = client_sock;

        thread_t thread;
        if (thread_create(&thread, (void *)handle_client, sock_ptr) != 0) {
            fprintf(stderr, "Failed to create thread\n");
            free(sock_ptr);
            CLOSE_SOCKET(client_sock);
            continue;
        }

        /* Detach thread (we don't need to join it) */
        #ifdef _WIN32
        CloseHandle(thread);
        #else
        pthread_detach(thread);
        #endif
    }

    /* Cleanup */
    printf("\n[SERVER] Cleaning up...\n");
    client_manager_cleanup(&g_clients);
    room_manager_cleanup(&g_rooms);
    CLOSE_SOCKET(g_server_sock);
    platform_cleanup();

    printf("[SERVER] Shutdown complete\n");
    return 0;
}
