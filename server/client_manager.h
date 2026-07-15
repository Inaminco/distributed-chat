#ifndef CLIENT_MANAGER_H
#define CLIENT_MANAGER_H

#include "../common/utils.h"
#include "../common/protocol.h"

/* Client Structure */
typedef struct client {
    socket_t sock;
    char username[USERNAME_MAX];
    char current_room[ROOMNAME_MAX];
    int active;
    struct client *next;
} client_t;

/* Client Manager */
typedef struct {
    client_t *head;
    int count;
    mutex_t mutex;
} client_manager_t;

/* Initialize client manager */
void client_manager_init(client_manager_t *cm);

/* Cleanup client manager */
void client_manager_cleanup(client_manager_t *cm);

/* Add a new client */
int client_add(client_manager_t *cm, socket_t sock, const char *username);

/* Remove a client */
int client_remove(client_manager_t *cm, socket_t sock);

/* Find client by socket */
client_t *client_find_by_socket(client_manager_t *cm, socket_t sock);

/* Find client by username */
client_t *client_find_by_username(client_manager_t *cm, const char *username);

/* Set client username */
int client_set_username(client_manager_t *cm, socket_t sock, const char *username);

/* Set client room */
int client_set_room(client_manager_t *cm, socket_t sock, const char *room);

/* Get client count */
int client_get_count(client_manager_t *cm);

/* Send message to all clients */
void client_broadcast(client_manager_t *cm, const char *message, socket_t exclude);

/* Send message to all clients in a room */
void client_broadcast_room(client_manager_t *cm, const char *room, const char *message, socket_t exclude);

#endif /* CLIENT_MANAGER_H */
