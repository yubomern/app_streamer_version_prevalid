#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>

#define RTSP_PORT 554
#define BUFFER_SIZE 2048
#define REALM "My GStreamer RTSP Server"

typedef struct {
    char username[32];
    char password[32];
} User;

User authorized_users[] = {
    {"admin", "password123"},
    {"user", "stream456"}
};
int user_count = sizeof(authorized_users) / sizeof(User);

/* Base64 implementation */
static const char base64_chars[] = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int base64_decode(const char *input, char *output) {
    int i, j;
    unsigned char char_array_4[4], char_array_3[3];
    int output_idx = 0;

    for (i = 0; input[i] != '\0' && input[i] != '='; i++) {
        const char *pos = strchr(base64_chars, input[i]);
        if (!pos) return -1;
        char_array_4[i % 4] = pos - base64_chars;
        
        if (i % 4 == 3) {
            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            for (j = 0; j < 3; j++)
                output[output_idx++] = char_array_3[j];
        }
    }

    if (i % 4) {
        for (j = i % 4; j < 4; j++)
            char_array_4[j] = 0;

        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

        for (j = 0; j < i % 4 - 1; j++)
            output[output_idx++] = char_array_3[j];
    }

    output[output_idx] = '\0';
    return output_idx;
}

void log_message(const char* message, const char* ip) {
    time_t now;
    time(&now);
    char timestr[20];
    strftime(timestr, sizeof(timestr), "[%Y-%m-%d %H:%M:%S]", localtime(&now));
    printf("%s %s %s\n", timestr, message, ip);
}

static gboolean authenticate(GstRTSPServer *server, GstRTSPClient *client,
                           GstRTSPContext *ctx, gpointer user_data) {
    const gchar *auth = gst_rtsp_message_get_header(ctx->request, "Authorization");
    GstRTSPConnection *conn = gst_rtsp_client_get_connection(client);
    const gchar *client_ip = gst_rtsp_connection_get_ip(conn);

    if (auth == NULL) {
        log_message("RTSP authentication missing from", client_ip);
        return FALSE;
    }

    char username[32] = {0};
    char password[32] = {0};

    if (strncmp(auth, "Basic ", 6) != 0) {
        log_message("RTSP unsupported auth type from", client_ip);
        return FALSE;
    }

    char decoded[BUFFER_SIZE];
    if (base64_decode(auth + 6, decoded) < 0) {
        log_message("RTSP invalid base64 encoding from", client_ip);
        return FALSE;
    }

    char* colon = strchr(decoded, ':');
    if (colon == NULL) {
        log_message("RTSP malformed credentials from", client_ip);
        return FALSE;
    }

    *colon = '\0';
    strncpy(username, decoded, 32);
    strncpy(password, colon + 1, 32);

    for (int i = 0; i < user_count; i++) {
        if (strcmp(username, authorized_users[i].username) == 0 &&
            strcmp(password, authorized_users[i].password) == 0) {
            log_message("RTSP authentication successful for", username);
            return TRUE;
        }
    }

    log_message("RTSP authentication failed from", client_ip);
    return FALSE;
}

static gboolean check_connection(GstRTSPServer *server, GstRTSPClient *client,
                               gpointer user_data) {
    GstRTSPConnection *conn = gst_rtsp_client_get_connection(client);
    const gchar *client_ip = gst_rtsp_connection_get_ip(conn);
    log_message("RTSP connection from", client_ip);
    return TRUE;
}

static void client_closed(GstRTSPClient *client, gpointer user_data) {
    GstRTSPConnection *conn = gst_rtsp_client_get_connection(client);
    const gchar *client_ip = gst_rtsp_connection_get_ip(conn);
    log_message("RTSP connection closed for", client_ip);
}

int main(int argc, char *argv[]) {
    GMainLoop *loop;
    GstRTSPServer *server;
    GstRTSPMountPoints *mounts;
    GstRTSPMediaFactory *factory;

    /* Initialize GStreamer */
    gst_init(&argc, &argv);

    /* Create a server instance */
    server = gst_rtsp_server_new();
    gst_rtsp_server_set_service(server, "554");
    gst_rtsp_server_set_address(server, "0.0.0.0");

    /* Set authentication callback */
    g_signal_connect(server, "client-connected", G_CALLBACK(check_connection), NULL);
    g_signal_connect(server, "authenticate", G_CALLBACK(authenticate), NULL);
    g_signal_connect(server, "client-closed", G_CALLBACK(client_closed), NULL);

    /* Get the mount points for this server */
    mounts = gst_rtsp_server_get_mount_points(server);

    /* Create a media factory for a test stream */
    factory = gst_rtsp_media_factory_new();
    gst_rtsp_media_factory_set_launch(factory, 
        "( videotestsrc ! video/x-raw,width=640,height=480,framerate=30/1 ! "
        "x264enc ! rtph264pay name=pay0 pt=96 )");
    
    gst_rtsp_media_factory_set_shared(factory, TRUE);
    gst_rtsp_mount_points_add_factory(mounts, "/test", factory);
    g_object_unref(mounts);

    /* Attach the server to the default maincontext */
    if (gst_rtsp_server_attach(server, NULL) == 0) {
        g_printerr("Failed to attach server\n");
        return -1;
    }

    /* Start serving */
    loop = g_main_loop_new(NULL, FALSE);
    printf("GStreamer RTSP Server running on port %d...\n", RTSP_PORT);
    printf("Stream available at: rtsp://<server-ip>:554/test\n");
    g_main_loop_run(loop);

    /* Clean up */
    g_main_loop_unref(loop);
    g_object_unref(server);

    return 0;
}
