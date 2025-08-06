#include "loggerapp.h"
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
// Initializes the logger
int logger_init(Logger *logger, const char *filename) {
    logger->log_file = fopen(filename, "a+");
    if (!logger->log_file) {
        return -1;
    }
    pthread_mutex_init(&logger->log_lock, NULL);
    return 0;
}

// Logs a message with a timestamp
void logger_log(Logger *logger, const char *message) {
    LOG_LOCK(logger);

    // Get the current time
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    
    char time_str[20];
    strftime(time_str, 20, "%Y-%m-%d %H:%M:%S", tm_info);

    // Log the message with a timestamp
    fprintf(logger->log_file, "[%s] %s\n", time_str, message);
    fflush(logger->log_file);  // Ensure it is written to file immediately
    
    LOG_UNLOCK(logger);
}

// Cleans up the logger
void logger_cleanup(Logger *logger) {
    if (logger->log_file) {
        fclose(logger->log_file);
    }
    pthread_mutex_destroy(&logger->log_lock);
}

// GStreamer Bus callback
gboolean bus_callback(GstBus *bus, GstMessage *message, gpointer user_data) {
    Logger *logger = (Logger *)user_data;
    
    // Handle different types of GStreamer messages (like errors or state changes)
    switch (GST_MESSAGE_TYPE(message)) {
        case GST_MESSAGE_ERROR: {
            GError *err = NULL;
            gchar *debug_info = NULL;
            gst_message_parse_error(message, &err, &debug_info);
            
            logger_log(logger, err->message);
            g_clear_error(&err);
            g_free(debug_info);
            break;
        }
        case GST_MESSAGE_WARNING: {
            GError *err = NULL;
            gchar *debug_info = NULL;
            gst_message_parse_warning(message, &err, &debug_info);
            logger_log(logger, err->message);
            g_clear_error(&err);
            g_free(debug_info);
            break;
        }
        case GST_MESSAGE_EOS: {
            logger_log(logger, "End of Stream reached.");
            break;
        }
        default:
            break;
    }
    return TRUE;
}
