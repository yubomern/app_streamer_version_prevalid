#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "udp_client.h"

pthread_mutex_t mutexlog; // Define the variable
int flag_auth = 0;        // Define the variable and initialize if needed
char usernamelog[50];     // Define the variable
char passwordlog[50];     // Define the variable
int flag_ip = 0;          // Define the variable
char *authorized_ips[10]; // Define the variable
int ip_countlog = 0;   


void *watcher_thread(void *arg) {
    int sockfd;
    struct sockaddr_in servaddr;
    char buffer[BUFFER_SIZE];

    // Create socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return NULL;
    }

    // Server address
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(8080); // Server port
    servaddr.sin_addr.s_addr = INADDR_ANY; // Any IP address

    // Bind the socket to the server address
    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        return NULL;
    }

    while (1) {
        int n;
        socklen_t len = sizeof(servaddr);
        n = recvfrom(sockfd, (char *)buffer, BUFFER_SIZE, MSG_WAITALL,
                     (struct sockaddr *)&servaddr, &len);
        buffer[n] = '\0';

        // Process the received message
        printf("Received: %s\n", buffer);
    }

    close(sockfd);
    return NULL;
}

void read_config() {
    
    FILE *file = fopen(myfilelogg.filelog, "r");
    if (!file) {
        perror("Could not open config file");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, "flag_auth")) {
            sscanf(line, "flag_auth=%d", &flag_auth);
        } else if (strstr(line, "username")) {
            sscanf(line, "username=%s", usernamelog);
        } else if (strstr(line, "password")) {
            sscanf(line, "password=%s", passwordlog);
        } else if (strstr(line, "flag_ip")) {
            sscanf(line, "flag_ip=%d", &flag_ip);
        } else if (strstr(line, "autorized_ip")) {
            char *token = strtok(line + strlen("autorized_ip="), ",");
            while (token != NULL && ip_countlog < 10) {
                authorized_ips[ip_countlog++] = strdup(token);
                token = strtok(NULL, ",");
            }
        }else if (strstr(line, "banned_ip")) {
            char *token = strtok(line + strlen("banned_ip="), ",");
            while (token != NULL && ip_countlog < 10) {
                authorized_ips[ip_countlog++] = strdup(token);
                token = strtok(NULL, ",");
            }
        }

        } 
    
    fclose(file);
}

