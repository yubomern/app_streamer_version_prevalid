#include <stdio.h>
#include <time.h>
#include <stdlib.h>

void log_message(const char *message) {
    FILE *log_file = fopen("app.log", "a");
    if (log_file == NULL) {
        perror("Error opening log file");
        return;
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[25];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
    fprintf(log_file, "[%s] %s\n", timestamp, message);
    fclose(log_file);
}





