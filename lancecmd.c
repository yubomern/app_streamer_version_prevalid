#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include  "lancecmd.h"

#define MAX_BUFFER 1024

// Function to run a command and log the output
int runcmd(const char *cmdrun, int flag) {
    FILE *filecmd = NULL;
    FILE *ferror = NULL, *cmdretrun = NULL;
    char buffer[MAX_BUFFER];

    ferror = fopen("error_log.txt", "a+");
    cmdretrun = fopen("commandereturn.txt", "a+");

    filecmd = popen(cmdrun, "r");
    if (!filecmd) {
        fprintf(ferror, "Error opening process for command: %s\n", cmdrun);
        fclose(ferror);
        return -1;
    }

    while (fgets(buffer, MAX_BUFFER, filecmd)) {
        fprintf(cmdretrun, "%s", buffer);
    }

    pclose(filecmd);
    fclose(cmdretrun);
    fclose(ferror);
    return 0;
}

// Thread function to call runcmd
void *thread_function(void *arg) {
    const char *command = (const char *)arg;
    runcmd(command, 0);
    return NULL;
}

int mainruner(const char *command) {
    pthread_t thread;
    

    // Create a new thread
    if (pthread_create(&thread, NULL, thread_function, (void *)command) != 0) {
        fprintf(stderr, "Error creating thread\n");
        return 1;
    }

    // Wait for the thread to finish
    pthread_join(thread, NULL);
    
    printf("Command executed and output logged.\n");
    return 0;
}