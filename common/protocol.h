#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* Message Types */
#define MSG_TYPE_MSG      "MSG"
#define MSG_TYPE_PRIVMSG  "PRIVMSG"
#define MSG_TYPE_CMD      "CMD"
#define MSG_TYPE_ACK      "ACK"
#define MSG_TYPE_ERROR    "ERROR"
#define MSG_TYPE_JOIN     "JOIN"
#define MSG_TYPE_LEAVE    "LEAVE"
#define MSG_TYPE_LIST     "LIST"
#define MSG_TYPE_WHO      "WHO"
#define MSG_TYPE_ONLINE   "ONLINE"
#define MSG_TYPE_ROOMS    "ROOMS"

/* Message Format: [TYPE:LENGTH]payload\n */
#define MSG_HEADER_MAX    32
#define MSG_PAYLOAD_MAX   4096
#define MSG_TOTAL_MAX     (MSG_HEADER_MAX + MSG_PAYLOAD_MAX)

/* User Constants */
#define USERNAME_MAX      32
#define ROOMNAME_MAX      32

/* Server Constants */
#define MAX_CLIENTS       128
#define MAX_ROOMS         64
#define DEFAULT_PORT      8888
#define DEFAULT_ROOM      "#general"

/* Command Prefixes */
#define CMD_PREFIX        "/"

/* Message Structure */
typedef struct {
    char type[16];
    uint32_t length;
    char payload[MSG_PAYLOAD_MAX];
} message_t;

/* Encode a message into buffer: [TYPE:LENGTH]payload\n */
static inline int msg_encode(char *buf, size_t bufsize, const char *type, const char *payload) {
    int len = (int)strlen(payload);
    int written = snprintf(buf, bufsize, "[%s:%d]%s\n", type, len, payload);
    if (written < 0 || (size_t)written >= bufsize) return -1;
    return written;
}

/* Decode a message from buffer. Returns 0 on success, -1 on error. */
static inline int msg_decode(const char *buf, message_t *msg) {
    if (!buf || !msg) return -1;

    /* Parse [TYPE:LENGTH] */
    if (buf[0] != '[') return -1;

    const char *colon = strchr(buf, ':');
    const char *bracket = strchr(buf, ']');
    if (!colon || !bracket || colon > bracket) return -1;

    int typelen = (int)(colon - buf - 1);
    if (typelen <= 0 || typelen >= (int)sizeof(msg->type)) return -1;

    strncpy(msg->type, buf + 1, typelen);
    msg->type[typelen] = '\0';

    msg->length = (uint32_t)atoi(colon + 1);

    /* Payload starts after ] */
    const char *payload = bracket + 1;
    /* Remove trailing newline if present */
    int paylen = (int)msg->length;
    if (paylen >= (int)sizeof(msg->payload)) paylen = (int)sizeof(msg->payload) - 1;

    strncpy(msg->payload, payload, paylen);
    msg->payload[paylen] = '\0';

    return 0;
}

#endif /* PROTOCOL_H */
