#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "portnumber.h"

int read_port_from_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        return -1;
    }

    char line[256];
    int port = -1;

    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "port=", 5) == 0) {
            port = atoi(line + 5);  // Convert the value after "port="
            break;
        }
    }

    fclose(file);
    return port;
}
