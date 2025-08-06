#ifndef MAIN_H
#define MAIN_H

#define PORT 9090
#define OVERLAY_FILE "text_overlay.txt"

int setup_server_socket();
void handle_client(int client_sock);

#endif
