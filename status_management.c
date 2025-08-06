#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    OFFLINE,
    ONLINE
} Status;

const char *STATUS_FILE = "status.txt";

// Convert enum to string
const char *status_to_string(Status status) {
    return status == ONLINE ? "ONLINE" : "OFFLINE";
}

// Save status to file
void save_status(Status status) {
    FILE *file = fopen(STATUS_FILE, "w");
    if (file == NULL) {
        perror("Failed to save status");
        return;
    }
    fprintf(file, "%d\n", status);
    fclose(file);
}

// Load status from file
Status load_status() {
    FILE *file = fopen(STATUS_FILE, "r");
    if (file == NULL) {
        return OFFLINE;
    }

    int value;
    fscanf(file, "%d", &value);
    fclose(file);

    return (value == ONLINE) ? ONLINE : OFFLINE;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s [login|logout|status]\n", argv[0]);
        return 1;
    }

    Status current_status = load_status();

    if (strcmp(argv[1], "login") == 0) {
        current_status = ONLINE;
        save_status(current_status);
        printf("Logged in. Status is now: %s\n", status_to_string(current_status));
    } else if (strcmp(argv[1], "logout") == 0) {
        current_status = OFFLINE;
        save_status(current_status);
        printf("Logged out. Status is now: %s\n", status_to_string(current_status));
    } else if (strcmp(argv[1], "status") == 0) {
        printf("Current status: %s\n", status_to_string(current_status));
    } else {
        printf("Unknown command: %s\n", argv[1]);
        printf("Usage: %s [login|logout|status]\n", argv[0]);
        return 1;
    }

    return 0;
}
