#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <gio/gio.h>

#define KICK_IP "152.228.142.4"  // Change this to the IP you want to kick
/*
static void kick_client_by_ip(GstRTSPServer *server, const gchar *ip_to_kick) {
    GstRTSPSessionPool *pool = gst_rtsp_server_get_session_pool(server);
    GList *sessions = gst_rtsp_session_pool_get_sessions(pool);

    for (GList *l = sessions; l != NULL; l = l->next) {
        GstRTSPSession *session = (GstRTSPSession *)l->data;
        GstRTSPConnection *conn = gst_rtsp_session_get_connection(session);
        if (!conn) continue;

        const gchar *ip = gst_rtsp_connection_get_ip(conn);
        if (g_strcmp0(ip, ip_to_kick) == 0) {
            g_print("[INFO] Removing session from IP: %s\n", ip);
            gst_rtsp_session_pool_remove(pool, session);
        }
    }

    g_list_free_full(sessions, (GDestroyNotify) gst_rtsp_session_unref);
    g_object_unref(pool);
}
*/
static void client_connected(GstRTSPClient *client, gpointer user_data) {
    gchar *ip = gst_rtsp_connection_get_ip(gst_rtsp_client_get_connection(client));
    g_print("[INFO] New client connected from IP: %s\n", ip);

    if (g_strcmp0(ip, KICK_IP) == 0) {
        g_print("[WARN] Kicking blocked IP: %s\n", ip);
        gst_rtsp_client_close(client);
    }
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    GstRTSPServer *server = gst_rtsp_server_new();
    gst_rtsp_server_set_service(server, "8556");  // Custom port

    // Connect signal to monitor client connections
    g_signal_connect(server, "client-connected", (GCallback) client_connected, NULL);

    // Set up media factory
    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(server);
    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();

    // Test video stream pipeline
    gst_rtsp_media_factory_set_launch(factory,
        "( videotestsrc is-live=true ! x264enc tune=zerolatency ! rtph264pay name=pay0 pt=96 )");

    gst_rtsp_mount_points_add_factory(mounts, "/test", factory);
    g_object_unref(mounts);

    // Attach server to main context
    if (gst_rtsp_server_attach(server, NULL) == 0) {
        g_printerr("Failed to attach RTSP server\n");
        return -1;
    }

    g_print("RTSP Server running at rtsp://127.0.0.1:8556/test\n");

    // Run main loop
    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);

    return 0;
}
