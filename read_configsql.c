#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include "read_configsql.h"

int load_config(const char *filename, DBConfig *config) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening config file");
        return 0;
    }

    char line[512];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "DB_HOST=", 8) == 0) {
            sscanf(line + 8, "%255s", config->db_host);
        } else if (strncmp(line, "DB_USER=", 8) == 0) {
            sscanf(line + 8, "%255s", config->db_user);
        } else if (strncmp(line, "DB_PASS=", 8) == 0) {
            sscanf(line + 8, "%255s", config->db_pass);
        } else if (strncmp(line, "DB_NAME=", 8) == 0) {
            sscanf(line + 8, "%255s", config->db_name);
        }
    }

    fclose(file);
    return 1;
}

void *load_config_thread(void *arg) {
    DBConfig *config = (DBConfig *)arg;
    if (load_config("sql_conf.txt", config)) {
        printf("[THREAD] Configuration loaded successfully!\n");
    } else {
        printf("[THREAD] Failed to load configuration.\n");
    }
    return NULL;
}
