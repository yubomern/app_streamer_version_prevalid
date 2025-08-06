#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_IP "127.0.0.1"  // Change to server IP
#define PORT 12345
#define BUFFER_SIZE 4096

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    
    // Create socket
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    
    // Convert IPv4 address from text to binary form
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        perror("invalid address");
        exit(EXIT_FAILURE);
    }
    
    // Connect to server
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connection failed");
        exit(EXIT_FAILURE);
    }
    
    printf("Connected to server. Starting VLC player...\n");
    
    // Open a pipe to VLC
    FILE *vlc_pipe = popen("vlc - --demux=mp4", "w");
    if (!vlc_pipe) {
        perror("failed to open VLC");
        close(sock);
        exit(EXIT_FAILURE);
    }
    
    // Read from socket and write to VLC
    while ((bytes_read = read(sock, buffer, BUFFER_SIZE)) > 0) {
        if (fwrite(buffer, 1, bytes_read, vlc_pipe) != bytes_read) {
            perror("write to VLC failed");
            break;
        }
        fflush(vlc_pipe);
    }
    
    printf("Video playback completed.\n");
    
    pclose(vlc_pipe);
    close(sock);
    
    return 0;
}
