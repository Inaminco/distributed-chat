#ifndef CLIENT_H
#define CLIENT_H

#include "../common/utils.h"
#include "../common/protocol.h"

/* Client State */
typedef struct {
    socket_t sock;
    char username[USERNAME_MAX];
    char current_room[ROOMNAME_MAX];
    int running;
    mutex_t print_mutex;
} client_state_t;

/* Initialize client state */
void client_state_init(client_state_t *state, socket_t sock);

/* Cleanup client state */
void client_state_cleanup(client_state_t *state);

/* Connect to server */
socket_t connect_to_server(const char *host, int port);

/* Thread function for receiving messages */
THREAD_FUNC receive_thread(void *arg);

/* Thread function for sending messages */
THREAD_FUNC send_thread(void *arg);

/* Display received message */
void display_message(const char *type, const char *payload);

/* Print with mutex for thread safety */
void safe_print(client_state_t *state, const char *fmt, ...);

#endif /* CLIENT_H */
