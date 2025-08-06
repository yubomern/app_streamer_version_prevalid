// login.h

#ifndef LOGIN_H
#define LOGIN_H

#include <gst/rtsp-server/rtsp-server.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

extern GMutex login_mutex;
GstRTSPAuth *create_authentication();


void spawn_logger_process();
#endif // LOGIN_H
