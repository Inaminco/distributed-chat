#include "client_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void client_manager_init(client_manager_t *cm) {
    cm->head = NULL;
    cm->count = 0;
    mutex_init(&cm->mutex);
}

void client_manager_cleanup(client_manager_t *cm) {
    client_t *current = cm->head;
    while (current) {
        client_t *next = current->next;
        CLOSE_SOCKET(current->sock);
        free(current);
        current = next;
    }
    cm->head = NULL;
    cm->count = 0;
    mutex_destroy(&cm->mutex);
}

int client_add(client_manager_t *cm, socket_t sock, const char *username) {
    client_t *new_client = (client_t *)malloc(sizeof(client_t));
    if (!new_client) return -1;

    new_client->sock = sock;
    strncpy(new_client->username, username, USERNAME_MAX - 1);
    new_client->username[USERNAME_MAX - 1] = '\0';
    strncpy(new_client->current_room, DEFAULT_ROOM, ROOMNAME_MAX - 1);
    new_client->current_room[ROOMNAME_MAX - 1] = '\0';
    new_client->active = 1;

    mutex_lock(&cm->mutex);
    new_client->next = cm->head;
    cm->head = new_client;
    cm->count++;
    mutex_unlock(&cm->mutex);

    return 0;
}

int client_remove(client_manager_t *cm, socket_t sock) {
    mutex_lock(&cm->mutex);

    client_t *prev = NULL;
    client_t *current = cm->head;

    while (current) {
        if (current->sock == sock) {
            if (prev) {
                prev->next = current->next;
            } else {
                cm->head = current->next;
            }
            cm->count--;
            CLOSE_SOCKET(current->sock);
            free(current);
            mutex_unlock(&cm->mutex);
            return 0;
        }
        prev = current;
        current = current->next;
    }

    mutex_unlock(&cm->mutex);
    return -1;
}

client_t *client_find_by_socket(client_manager_t *cm, socket_t sock) {
    mutex_lock(&cm->mutex);

    client_t *current = cm->head;
    while (current) {
        if (current->sock == sock) {
            mutex_unlock(&cm->mutex);
            return current;
        }
        current = current->next;
    }

    mutex_unlock(&cm->mutex);
    return NULL;
}

client_t *client_find_by_username(client_manager_t *cm, const char *username) {
    mutex_lock(&cm->mutex);

    client_t *current = cm->head;
    while (current) {
        if (strcmp(current->username, username) == 0) {
            mutex_unlock(&cm->mutex);
            return current;
        }
        current = current->next;
    }

    mutex_unlock(&cm->mutex);
    return NULL;
}

int client_set_username(client_manager_t *cm, socket_t sock, const char *username) {
    client_t *client = client_find_by_socket(cm, sock);
    if (!client) return -1;

    /* Check if username is already taken */
    client_t *existing = client_find_by_username(cm, username);
    if (existing && existing->sock != sock) return -2;

    mutex_lock(&cm->mutex);
    strncpy(client->username, username, USERNAME_MAX - 1);
    client->username[USERNAME_MAX - 1] = '\0';
    mutex_unlock(&cm->mutex);

    return 0;
}

int client_set_room(client_manager_t *cm, socket_t sock, const char *room) {
    client_t *client = client_find_by_socket(cm, sock);
    if (!client) return -1;

    mutex_lock(&cm->mutex);
    strncpy(client->current_room, room, ROOMNAME_MAX - 1);
    client->current_room[ROOMNAME_MAX - 1] = '\0';
    mutex_unlock(&cm->mutex);

    return 0;
}

int client_get_count(client_manager_t *cm) {
    mutex_lock(&cm->mutex);
    int count = cm->count;
    mutex_unlock(&cm->mutex);
    return count;
}

void client_broadcast(client_manager_t *cm, const char *message, socket_t exclude) {
    mutex_lock(&cm->mutex);

    client_t *current = cm->head;
    while (current) {
        if (current->active && current->sock != exclude) {
            send(current->sock, message, (int)strlen(message), 0);
        }
        current = current->next;
    }

    mutex_unlock(&cm->mutex);
}

void client_broadcast_room(client_manager_t *cm, const char *room, const char *message, socket_t exclude) {
    mutex_lock(&cm->mutex);

    client_t *current = cm->head;
    while (current) {
        if (current->active && current->sock != exclude && 
            strcmp(current->current_room, room) == 0) {
            send(current->sock, message, (int)strlen(message), 0);
        }
        current = current->next;
    }

    mutex_unlock(&cm->mutex);
}
