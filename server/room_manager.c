#include "room_manager.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void room_manager_init(room_manager_t *rm) {
    rm->head = NULL;
    rm->count = 0;
    mutex_init(&rm->mutex);

    /* Create default room */
    room_get_or_create(rm, DEFAULT_ROOM);
}

void room_manager_cleanup(room_manager_t *rm) {
    room_t *current = rm->head;
    while (current) {
        room_t *next = current->next;
        free(current);
        current = next;
    }
    rm->head = NULL;
    rm->count = 0;
    mutex_destroy(&rm->mutex);
}

room_t *room_get_or_create(room_manager_t *rm, const char *name) {
    mutex_lock(&rm->mutex);

    /* Search for existing room */
    room_t *current = rm->head;
    while (current) {
        if (strcmp(current->name, name) == 0) {
            mutex_unlock(&rm->mutex);
            return current;
        }
        current = current->next;
    }

    /* Create new room */
    room_t *new_room = (room_t *)malloc(sizeof(room_t));
    if (!new_room) {
        mutex_unlock(&rm->mutex);
        return NULL;
    }

    strncpy(new_room->name, name, ROOMNAME_MAX - 1);
    new_room->name[ROOMNAME_MAX - 1] = '\0';
    strcpy(new_room->topic, "No topic set");
    new_room->user_count = 0;

    /* Add to list */
    new_room->next = rm->head;
    rm->head = new_room;
    rm->count++;

    mutex_unlock(&rm->mutex);
    return new_room;
}

int room_remove_if_empty(room_manager_t *rm, const char *name) {
    /* Don't remove default room */
    if (strcmp(name, DEFAULT_ROOM) == 0) return -1;

    mutex_lock(&rm->mutex);

    room_t *prev = NULL;
    room_t *current = rm->head;

    while (current) {
        if (strcmp(current->name, name) == 0) {
            if (current->user_count == 0) {
                if (prev) {
                    prev->next = current->next;
                } else {
                    rm->head = current->next;
                }
                rm->count--;
                free(current);
                mutex_unlock(&rm->mutex);
                return 0;
            }
            mutex_unlock(&rm->mutex);
            return -1; /* Room not empty */
        }
        prev = current;
        current = current->next;
    }

    mutex_unlock(&rm->mutex);
    return -1; /* Room not found */
}

void room_user_join(room_manager_t *rm, const char *name) {
    room_t *room = room_get_or_create(rm, name);
    if (room) {
        mutex_lock(&rm->mutex);
        room->user_count++;
        mutex_unlock(&rm->mutex);
    }
}

void room_user_leave(room_manager_t *rm, const char *name) {
    mutex_lock(&rm->mutex);

    room_t *current = rm->head;
    while (current) {
        if (strcmp(current->name, name) == 0) {
            if (current->user_count > 0) {
                current->user_count--;
            }
            break;
        }
        current = current->next;
    }

    mutex_unlock(&rm->mutex);

    /* Try to remove empty rooms */
    room_remove_if_empty(rm, name);
}

int room_get_count(room_manager_t *rm) {
    mutex_lock(&rm->mutex);
    int count = rm->count;
    mutex_unlock(&rm->mutex);
    return count;
}

int room_exists(room_manager_t *rm, const char *name) {
    mutex_lock(&rm->mutex);

    room_t *current = rm->head;
    while (current) {
        if (strcmp(current->name, name) == 0) {
            mutex_unlock(&rm->mutex);
            return 1;
        }
        current = current->next;
    }

    mutex_unlock(&rm->mutex);
    return 0;
}

int room_get_list(room_manager_t *rm, char *buf, size_t bufsize) {
    mutex_lock(&rm->mutex);

    int offset = 0;
    room_t *current = rm->head;

    while (current && (size_t)offset < bufsize - 1) {
        int written = snprintf(buf + offset, bufsize - offset, "%s (%d users)",
                              current->name, current->user_count);
        if (written < 0) break;
        offset += written;

        if (current->next && (size_t)offset < bufsize - 3) {
            buf[offset++] = ',';
            buf[offset++] = ' ';
        }

        current = current->next;
    }

    buf[offset] = '\0';
    mutex_unlock(&rm->mutex);

    return offset;
}
