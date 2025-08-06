#ifndef READ_CONFIGSQL_H
#define READ_CONFIGSQL_H

typedef struct {
    char db_host[256];
    char db_user[256];
    char db_pass[256];
    char db_name[256];
} DBConfig;

void *load_config_thread(void *arg);
int load_config(const char *filename, DBConfig *config);

#endif
