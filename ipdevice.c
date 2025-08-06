#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_link.h>
#include <sys/inotify.h>  // Pour inotify et les constantes IN_MODIFY, etc.
#include <pthread.h>      // Pour pthread_create, pthread_join
#include <unistd.h>       // Pour close()
#include "ipdevice.h"

int  get_ip_address(char *ip_address) {
    Data data;
    Ip myip;

    memset(&data, 0, sizeof(Data));
    memset(&myip, 0, sizeof(Ip));

    FILE *info = fopen("info.txt", "a+");
    if (info == NULL) {
        perror("Failed to open info.txt");
        exit(EXIT_FAILURE);
    }

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1) {
        fprintf(info, "Error creating socket\n");
        perror("socket error");
        fclose(info);
        exit(EXIT_FAILURE);
    }

    struct ifreq ifr;
    struct sockaddr_in *sin;
    struct if_nameindex *if_ni, *i;

    if_ni = if_nameindex();
    if (if_ni == NULL) {
        fprintf(info, "if_nameindex error\n");
        perror("nameindex error");
        close(sockfd);
        fclose(info);
        exit(EXIT_FAILURE);
    }

    int j = 0;
    int found = 0;  // Flag to indicate if an IP address was found

    for (i = if_ni; i->if_index != 0; i++) {
        if (strcmp(i->if_name, "lo") != 0) { // Exclude loopback
            strncpy(ifr.ifr_name, i->if_name, IFNAMSIZ - 1);
            if (ioctl(sockfd, SIOCGIFADDR, &ifr) == 0) {
                sin = (struct sockaddr_in *)&ifr.ifr_addr;
                j++;
                myip.ip_node = j;

                /* Store the IP Address safely */
                strncpy(myip.ip_address, inet_ntoa(sin->sin_addr), sizeof(myip.ip_address) - 1);
                myip.ip_address[sizeof(myip.ip_address) - 1] = '\0';

                data.data_id = j;
                strncpy(data.ip_address, myip.ip_address, sizeof(data.ip_address) - 1);
                data.ip_address[sizeof(data.ip_address) - 1] = '\0';

                strncpy(ip_address, inet_ntoa(sin->sin_addr), BUF_SIZE - 1);
                ip_address[BUF_SIZE - 1] = '\0';

                fprintf(info, "IP: %s, Node: %d, Data ID: %d\n", myip.ip_address, myip.ip_node, data.data_id);

                found = 1;
                break;  // Exit loop after first valid interface
            }
        }
    }

    if (!found) {
        printf("No active interface found with an IP address\n");
        fprintf(info, "Error: No active interface with an IP address\n");
        close(sockfd);
        fclose(info);
        if_freenameindex(if_ni);
        exit(EXIT_FAILURE);
    }

    if_freenameindex(if_ni);
    close(sockfd);
    fclose(info);
    return 0;
}


// Function that handles file change events in a separate thread
void* handle_file_change(void* arg) {
    thread_data_t* data = (thread_data_t*) arg;
    int fd = data->fd;
    char* filename = data->filename;
    free(data);

    char buffer[BUF_LEN_IP];
    ssize_t length;
    while (1) {
        length = read(fd, buffer, BUF_LEN_IP);
        if (length < 0) {
            perror("read");
            return NULL;
        }

        // Loop over all events
        for (ssize_t i = 0; i < length; i +=  EVENT_IP + ((struct inotify_event *) &buffer[i])->len) {
            struct inotify_event *event = (struct inotify_event *) &buffer[i];
            if (event->mask & IN_MODIFY) {
                printf("File %s was modified\n", filename);
            }
            if (event->mask & IN_DELETE) {
                printf("File %s was deleted\n", filename);
            }
            if (event->mask & IN_CREATE) {
                printf("File %s was created\n", filename);
            }
        }
    }
    return NULL;
}


int mainip(const char *filename) {
    // Path to the file you want to watch
   

    // Create an inotify instance
    int fd = inotify_init();
    if (fd == -1) {
        perror("inotify_init");
        return - 1;
    }

    // Add a watch on the file
    int wd = inotify_add_watch(fd, filename, IN_MODIFY | IN_CREATE | IN_DELETE);
    if (wd == -1) {
        perror("inotify_add_watch");
        return  -1;
    }

    // Fork the process
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return  -1;
    }

    if (pid == 0) {
        // Child process - handle file changes in a separate thread
        pthread_t thread;
        thread_data_t *data = malloc(sizeof(thread_data_t));
        data->fd = fd;
        data->filename = strdup(filename);

        if (pthread_create(&thread, NULL, handle_file_change, (void*) data) != 0) {
            perror("pthread_create");
            return  -1;
        }

        // Wait for the thread to finish (it will run indefinitely until killed)
        pthread_join(thread, NULL);
    } else {
        // Parent process - just wait for the child process to finish
        printf("Parent process, watching for file changes in the background...\n");
        wait(NULL);
    }

    // Cleanup
    close(fd);
    return 0;
}