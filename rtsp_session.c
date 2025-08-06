#include "rtsp_session.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SESSIONS 100

typedef struct {
    char ip[16];
    int active;
} Session;

static Session sessions[MAX_SESSIONS];

int find_session_index(const char *ip) {
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (sessions[i].active && strcmp(sessions[i].ip, ip) == 0) {
            return i;
        }
    }
    return -1;
}

int is_ip_blocked(const char *ip) {
    return find_session_index(ip) != -1;
}

int create_session(const char *ip) {
    if (is_ip_blocked(ip)) {
        return 0; // Already active
    }

    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (!sessions[i].active) {
            strncpy(sessions[i].ip, ip, 15);
            sessions[i].ip[15] = '\0';
            sessions[i].active = 1;
            return 1;
        }
    }
    return 0; // Max session limit reached
}

void remove_session(const char *ip) {
    int idx = find_session_index(ip);
    if (idx >= 0) {
        sessions[idx].active = 0;
    }
}

void list_sessions() {
    printf("Active Sessions:\n");
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (sessions[i].active) {
            printf("- %s\n", sessions[i].ip);
        }
    }
}
