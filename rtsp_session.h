#ifndef RTSP_SESSION_H
#define RTSP_SESSION_H

int is_ip_blocked(const char *ip);
int create_session(const char *ip);
void remove_session(const char *ip);
void list_sessions();

#endif // RTSP_SESSION_H
