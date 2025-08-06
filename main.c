#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <errno.h>
#include "main.h"
#include "func.h"

#define EVENT_BUF_LEN (1024 * (sizeof(struct inotify_event) + 16))

void* inotify_thread(void *arg) {
    int client_sock = *(int*)arg;
    int fd = inotify_init1(IN_NONBLOCK);
    if (fd < 0) {
        perror("inotify_init");
        return NULL;
    }

    int wd = inotify_add_watch(fd, OVERLAY_FILE, IN_MODIFY);
    if (wd == -1) {
        perror("inotify_add_watch");
        close(fd);
        return NULL;
    }

    char buffer[EVENT_BUF_LEN];

    while (1) {
        int length = read(fd, buffer, EVENT_BUF_LEN);
        if (length < 0 && errno != EAGAIN) {
            perror("read");
            break;
        }
        if (length > 0) {
            char *text = read_overlay_text(OVERLAY_FILE);
            send(client_sock, text, strlen(text), 0);
        }
        sleep(1);
    }

    inotify_rm_watch(fd, wd);
    close(fd);
    return NULL;
}

void handle_client(int client_sock) {
    pthread_t inotify_tid;
    pthread_create(&inotify_tid, NULL, inotify_thread, &client_sock);
    pthread_detach(inotify_tid);

    // Keep the connection open
    while (1) {
        sleep(1);
    }
}

int setup_server_socket() {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr*)&server, sizeof(server)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    listen(sockfd, 1);
    printf("Server listening on port %d...\n", PORT);

    int client_sock = accept(sockfd, (struct sockaddr*)&client, &len);
    if (client_sock < 0) {
        perror("accept");
        exit(EXIT_FAILURE);
    }

    return client_sock;
}

int main() {
    int client_sock = setup_server_socket();
    handle_client(client_sock);
    close(client_sock);
    return 0;
}
