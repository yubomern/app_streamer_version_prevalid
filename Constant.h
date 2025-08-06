#ifndef CONSTANT_H
#define CONSTANT_H
#define BANNED_IP_FILE "bannedip.txt"
#define TEXT_OVERLAY_PROPERTIES "line-align-mode=baseline line-alignment=center wrap-mode=word wrap=true"

#define DEFAULT_RTSP_PORT_STR "8554"
#define LOG_FILE_CLIENT "app_client_v2.log"
#define AUTHORIZED_IP "192.168.1.100" // IP 
#define DB_TABLE "audit_log"
#define MAX_ALLOWED_IPS 100
#define MAX_IP_LENGTH 64
#define DEFAULT_LATENCY_MS 2
#define MAX_LENGTH_TEXT_OVERLAY 70

#define MAX_IPS 100
#define IP_LENGTH 64

#define WIDTH  1920
#define HEIGHT 1080
#define FRAMERATE "30/1"
#define BASE_FONT_SIZE  12 // Scaled up for 1080p from original 24 for 480p
#define TEXT_PADDING 2 // Increased padding for larger resolution

// Define constants for MySQL connection parameters
#define DB_HOST "voip.alip.be"
#define DB_USER "u_flux_RSTP"
#define DB_PASS "#flux_RSTP#!!"
#define DB_NAME "EAGLE_local"

#define LOG_FILE "connection_log.txt"
#define AUTH_FILE "bannedip.txt"
#define LOG_FILE_IP "log.txt"
#define BAN_FILE "ip.txt"
//ip file
#define AUTHORIZED_IPS_FILE AUTH_FILE
#define BAN_LOG_FILE "ban.txt"
#define RETRY 3
#define STREAM_URL_FILE "stream_url.txt"
#define MAX_AFFECTED_ID_LENGTH 10

#define MAX_ALLOWED_IPS 100
#define MAX_IP_LENGTH 64


#endif

