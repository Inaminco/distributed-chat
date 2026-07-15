#ifndef ROOM_MANAGER_H
#define ROOM_MANAGER_H

#include "../common/utils.h"
#include "../common/protocol.h"

/* Room Structure */
typedef struct room {
    char name[ROOMNAME_MAX];
    char topic[128];
    int user_count;
    struct room *next;
} room_t;

/* Room Manager */
typedef struct {
    room_t *head;
    int count;
    mutex_t mutex;
} room_manager_t;

/* Initialize room manager */
void room_manager_init(room_manager_t *rm);

/* Cleanup room manager */
void room_manager_cleanup(room_manager_t *rm);

/* Create or get a room (creates if doesn't exist) */
room_t *room_get_or_create(room_manager_t *rm, const char *name);

/* Remove a room (if empty) */
int room_remove_if_empty(room_manager_t *rm, const char *name);

/* Increment user count in room */
void room_user_join(room_manager_t *rm, const char *name);

/* Decrement user count in room */
void room_user_leave(room_manager_t *rm, const char *name);

/* Get room count */
int room_get_count(room_manager_t *rm);

/* Check if room exists */
int room_exists(room_manager_t *rm, const char *name);

/* Get room list as string */
int room_get_list(room_manager_t *rm, char *buf, size_t bufsize);

#endif /* ROOM_MANAGER_H */
