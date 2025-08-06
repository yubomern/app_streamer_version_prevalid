// login.c

#include "login.h"
#include <gst/rtsp-server/rtsp-server.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define APP_AUTH_ACTIVE "loggin.txt"
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>


GMutex login_mutex; // define at global scope


GstRTSPAuth *create_authentication() {
    GstRTSPAuth *auth;
    GstRTSPToken *token;
    gchar *basic;

    auth = gst_rtsp_auth_new();

    // Anonymous user
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                               "anonymous", NULL);
    gst_rtsp_auth_set_default_token(auth, token);
    gst_rtsp_token_unref(token);

    // User
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                               "user", NULL);
    basic = gst_rtsp_auth_make_basic("user", "password");
    gst_rtsp_auth_add_basic(auth, basic, token);
    g_free(basic);
    gst_rtsp_token_unref(token);

    // Admin
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                               "admin", NULL);
    basic = gst_rtsp_auth_make_basic("admin", "power");
    gst_rtsp_auth_add_basic(auth, basic, token);
    g_free(basic);
    gst_rtsp_token_unref(token);

    // Admin2
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                               "admin2", NULL);
    basic = gst_rtsp_auth_make_basic("admin2", "power2");
    gst_rtsp_auth_add_basic(auth, basic, token);
    g_free(basic);
    gst_rtsp_token_unref(token);

    return auth;
}

// Helper to fork a child for external task
void spawn_logger_process() {
    g_mutex_lock(&login_mutex);

    struct timeval start_time, end_time;
    long diff_usec;

    gettimeofday(&start_time, NULL);
    FILE *filelogin = NULL;
    int flag_write = 1;
    filelogin = fopen(APP_AUTH_ACTIVE, "w+");
    if (!filelogin) {
        perror("error opened file");
        flag_write = -1;
    }

    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        execlp("echo", "echo", "Logger child process started", NULL);

        gettimeofday(&end_time, NULL);
        diff_usec = (end_time.tv_sec - start_time.tv_sec) * 1000000L +
                    (end_time.tv_usec - start_time.tv_usec);

        if (flag_write == 1) {
            fprintf(filelogin, "Child elapsed time: %ld microseconds\n", diff_usec);
            fprintf(filelogin, "info %d", getpid());
        }

        exit(0);
    }

    g_mutex_unlock(&login_mutex);
    fclose(filelogin);
}
