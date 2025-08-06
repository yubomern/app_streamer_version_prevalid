#ifndef LOGGERAPP_H
#define LOGGERAPP_H

#include <stdio.h>
#include <pthread.h>
#include <gst/gst.h>

// Logger structure
typedef struct {
    FILE *log_file;
    pthread_mutex_t log_lock;
} Logger;

// Initializes the logger
int logger_init(Logger *logger, const char *filename);

// Logs a message with a timestamp
void logger_log(Logger *logger, const char *message);

// Cleans up the logger
void logger_cleanup(Logger *logger);

// GStreamer Bus callback
gboolean bus_callback(GstBus *bus, GstMessage *message, gpointer user_data);

// Mutex lock/unlock macros for logger
#define LOG_LOCK(logger)   pthread_mutex_lock(&(logger)->log_lock)
#define LOG_UNLOCK(logger) pthread_mutex_unlock(&(logger)->log_lock)

#endif // LOGGERAPP_H
