#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 12345
#define BUFFER_SIZE 4096

int main() {
    int server_fd, client_fd;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    
    // Open the video file
    FILE *video_file = fopen("sample.mp4", "rb");
    if (!video_file) {
        perror("Failed to open video file");
        exit(EXIT_FAILURE);
    }
    
    // Create socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    
    // Listen for connections
    if (listen(server_fd, 3) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    
    printf("Server listening on port %d...\n", PORT);
    printf("Clients can connect with: vlc tcp://<server-ip>:12345 --demux=mp4\n");
    
    // Accept connection
    if ((client_fd = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("accept");
        exit(EXIT_FAILURE);
    }
    
    printf("Client connected from %s. Streaming video...\n", inet_ntoa(address.sin_addr));
    
    // Stream the video file
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, video_file)) > 0) {
        if (send(client_fd, buffer, bytes_read, 0) != bytes_read) {
            perror("send failed");
            break;
        }
        // Small delay to prevent overwhelming the network
        usleep(10000);
    }
    
    printf("Video streaming completed.\n");
    
    close(client_fd);
    close(server_fd);
    fclose(video_file);
    
    return 0;
}
