#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include "logger.h"

#define LOG_FILE "app.log"
#define MAX_LOG_QUEUE 100

typedef struct {
    char message[256];
} LogMessage;

typedef struct {
    LogMessage queue[MAX_LOG_QUEUE];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    FILE *logFile;
} LogQueue;

static LogQueue logQueue;
static pthread_t writerThread;
static int running = 1;

void* logWriterThread(void *arg) {
    while (running) {
        pthread_mutex_lock(&logQueue.mutex);
        while (logQueue.count == 0 && running) {
            pthread_cond_wait(&logQueue.not_empty, &logQueue.mutex);
        }

        if (!running && logQueue.count == 0) {
            pthread_mutex_unlock(&logQueue.mutex);
            break;
        }

        char message[256];
        strcpy(message, logQueue.queue[logQueue.head].message);
        logQueue.head = (logQueue.head + 1) % MAX_LOG_QUEUE;
        logQueue.count--;

        pthread_mutex_unlock(&logQueue.mutex);

        pthread_mutex_lock(&logQueue.mutex);
        fprintf(logQueue.logFile, "%s\n", message);
        fflush(logQueue.logFile);
        pthread_mutex_unlock(&logQueue.mutex);

        usleep(100000);
    }

    return NULL;
}

void initLogQueue() {
    logQueue.head = 0;
    logQueue.tail = 0;
    logQueue.count = 0;
    pthread_mutex_init(&logQueue.mutex, NULL);
    pthread_cond_init(&logQueue.not_empty, NULL);
    logQueue.logFile = fopen(LOG_FILE, "a");
    if (!logQueue.logFile) {
        perror("Error opening log file");
        exit(EXIT_FAILURE);
    }

    running = 1;
    pthread_create(&writerThread, NULL, logWriterThread, NULL);
}

void enqueueLog(const char *message) {
    pthread_mutex_lock(&logQueue.mutex);
    while (logQueue.count == MAX_LOG_QUEUE) {
        pthread_cond_wait(&logQueue.not_empty, &logQueue.mutex);
    }

    strncpy(logQueue.queue[logQueue.tail].message, message, sizeof(logQueue.queue[logQueue.tail].message) - 1);
    logQueue.queue[logQueue.tail].message[255] = '\0';  // Ensure null termination
    logQueue.tail = (logQueue.tail + 1) % MAX_LOG_QUEUE;
    logQueue.count++;

    pthread_cond_signal(&logQueue.not_empty);
    pthread_mutex_unlock(&logQueue.mutex);
}

void logMessage(const char *message) {
    enqueueLog(message);
}

void closeLogQueue() {
    pthread_mutex_lock(&logQueue.mutex);
    running = 0;
    pthread_cond_signal(&logQueue.not_empty); // Wake up thread if waiting
    pthread_mutex_unlock(&logQueue.mutex);

    pthread_join(writerThread, NULL);

    pthread_mutex_destroy(&logQueue.mutex);
    pthread_cond_destroy(&logQueue.not_empty);
    fclose(logQueue.logFile);
}
