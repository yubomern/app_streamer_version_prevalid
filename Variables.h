#ifndef VARIABLES_H
#define VARIABLES_H
#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <glib.h>



pthread_mutex_t ip_list_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    const char *filename;
} LoadIPsArgs;

typedef struct {
    const char *ip_to_check;
    int result;
} CheckIPArgs;
typedef struct {
    char  *ip ;
    int app_nd ;
}AppIplog;

typedef struct {
    int index;
    const gchar* uri;
} StreamArgs;


typedef struct {
    gchar *stream1_uri;
    gchar *stream2_uri;
    gint switch_interval;
    guint text_color;
    gchar *config_filename;
    gchar *text_filename;
    GstRTSPMediaFactory *factory;
    GMutex lock;
    guint port  ;
    gint latency_ms;
    GstElement *selector;
    GstElement *pipeline;
    GstElement *textoverlay;
    GstElement *src1_uridecodebin;
    GstElement *src2_uridecodebin;
    gboolean current_video_is_stream2;
    GMainLoop *loop;
    GstRTSPServer *server;
    gchar *rtspip ;
    gchar *rtspconnectip ;
    gchar *rtsponip ;
    gchar * username ; 
    gchar *password  ;
    gint flag_auth ;
    gboolean source1_ready;
    gboolean source2_ready;
    pthread_t logger_thread_handle;
    pthread_t overlay_thread_handle;
    pthread_t logger_thread;
    pthread_t overlay_thread;
    pthread_t config_thread_handle;
    pthread_t source1_thread;
    pthread_t source2_thread;
    char current_stream_url[512];

} AppState;

static AppState app_state = {0};


#endif